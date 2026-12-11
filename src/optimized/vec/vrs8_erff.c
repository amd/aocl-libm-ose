/*
 * Copyright (C) 2019-2026, Advanced Micro Devices. All rights reserved.
 * Copyright (C) 2026, David Maximiliano Hermitte. All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without modification,
 * are permitted provided that the following conditions are met:
 * 1. Redistributions of source code must retain the above copyright notice,
 *    this list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright notice,
 *    this list of conditions and the following disclaimer in the documentation
 *    and/or other materials provided with the distribution.
 * 3. Neither the name of the copyright holder nor the names of its contributors
 *    may be used to endorse or promote products derived from this software without
 *    specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS" AND
 * ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED
 * WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE DISCLAIMED.
 * IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT,
 * INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING,
 * BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA,
 * OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY,
 * WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
 * ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
 * POSSIBILITY OF SUCH DAMAGE.
 *
 */

/*
 * C implementation of erff single precision 256-bit vector version (v8s)
 *
 * Implementation Notes
 * ----------------------
 * Pure single-precision (FP32) AVX2+FMA implementation with <= 1.18 ULP
 * accuracy across all 2^32 IEEE-754 binary32 inputs (round-to-nearest):
 *
 *  - |x| < 1.0f (all-small fast path):
 *      erf(x) ~= x + x * P_6(x^2), evaluated via Estrin's scheme.
 *
 *  - 1.0f <= |x| < 1.65f (all-mid fast path):
 *      erf(|x|) ~= 1.0f - Q_6(|x| - 1.3125f), approximating erfc(|x|) directly
 *      to avoid catastrophic rounding near 1.0f while bypassing exp().
 *
 *  - |x| >= 3.92f (all-saturated fast path, ordered comparison excludes NaN):
 *      erf(x) = copysignf(1.0f, x).
 *
 *  - Tail / mixed vectors:
 *      For |x| >= 1.0f, erf(|x|) ~= 1.0f - exp(R_6(|x| - 2.0f) - x^2),
 *      quietly clamping |x| > 4.0f and NaN lanes to 4.0f (via _CMP_NLE_UQ +
 *      blendv) so neither clamp nor int32 conversion raises spurious FE_INVALID
 *      on quiet NaNs. Mixed vectors blend the small and tail evaluations
 *      lane-wise and restore NaNs via x + x (quietening sNaN).
 */

#include <stdint.h>
#include <immintrin.h>

#include <libm_util_amd.h>
#include <libm/alm_special.h>
#include <libm_macros.h>
#include <libm/types.h>
#include <libm/typehelper.h>
#include <libm/typehelper-vec.h>
#include <libm/compiler.h>
#include <libm/amd_funcs_internal.h>

static const struct {
    v_f32x8_t sign_mask;
    v_f32x8_t one;
    v_f32x8_t mid_bound;
    v_f32x8_t sat_bound;
    v_f32x8_t clamp_max;
    v_f32x8_t mid_center;
    v_f32x8_t tail_center;
    v_f32x8_t inv_ln2;
    v_f32x8_t ln2_hi;
    v_f32x8_t ln2_lo;
    v_f32x8_t magic_round;
    v_f32x8_t poly_small[7];
    v_f32x8_t poly_mid[7];
    v_f32x8_t poly_tail[7];
    v_f32x8_t poly_exp[5];
} v_erff_data = {
    .sign_mask   = _MM256_SET1_PS8(-0.0f),
    .one         = _MM256_SET1_PS8(1.0f),
    .mid_bound   = _MM256_SET1_PS8(1.65f),
    .sat_bound   = _MM256_SET1_PS8(3.92f),
    .clamp_max   = _MM256_SET1_PS8(4.0f),
    .mid_center  = _MM256_SET1_PS8(1.3125f),
    .tail_center = _MM256_SET1_PS8(2.0f),
    .inv_ln2     = _MM256_SET1_PS8(1.4426950408889634f),
    .ln2_hi      = _MM256_SET1_PS8(-0.693145751953125f),
    .ln2_lo      = _MM256_SET1_PS8(-1.428606765330187e-6f),
    .magic_round = _MM256_SET1_PS8(12582912.0f),

    /* Minimax coefficients for (erf(x) / x - 1) in z = x^2 on [0, 1] */
    .poly_small = {
        _MM256_SET1_PS8(+1.283791661e-1f),
        _MM256_SET1_PS8(-3.761261702e-1f),
        _MM256_SET1_PS8(+1.128351167e-1f),
        _MM256_SET1_PS8(-2.685113065e-2f),
        _MM256_SET1_PS8(+5.183666013e-3f),
        _MM256_SET1_PS8(-7.971720188e-4f),
        _MM256_SET1_PS8(+7.732564700e-5f),
    },

    /* Minimax coefficients for erfc(x) in u = x - 1.3125 on [1.0, 1.65] */
    .poly_mid = {
        _MM256_SET1_PS8(+6.343141943e-2f),
        _MM256_SET1_PS8(-2.015186250e-1f),
        _MM256_SET1_PS8(+2.644947171e-1f),
        _MM256_SET1_PS8(-1.642493308e-1f),
        _MM256_SET1_PS8(+1.955782063e-2f),
        _MM256_SET1_PS8(+3.878705204e-2f),
        _MM256_SET1_PS8(-2.122368291e-2f),
    },

    /* Minimax coefficients for log(erfc(x)) + x^2 in u = x - 2.0 on [1.0, 4.0] */
    .poly_tail = {
        _MM256_SET1_PS8(-1.364941001e+0f),
        _MM256_SET1_PS8(-4.181598723e-1f),
        _MM256_SET1_PS8(+7.624208182e-2f),
        _MM256_SET1_PS8(-1.649815217e-2f),
        _MM256_SET1_PS8(+3.535606433e-3f),
        _MM256_SET1_PS8(-7.123935502e-4f),
        _MM256_SET1_PS8(+1.873597212e-4f),
    },

    /* Minimax coefficients for exp(r) = 1 + r + r^2 * P(r) on [-ln(2)/2, ln(2)/2] */
    .poly_exp = {
        _MM256_SET1_PS8(+0.5f),
        _MM256_SET1_PS8(+0.1666666716337204f),
        _MM256_SET1_PS8(+0.041666485369205475f),
        _MM256_SET1_PS8(+0.008333360776305199f),
        _MM256_SET1_PS8(+0.0013930435525253415f),
    },
};

#define SIGN_MASK   v_erff_data.sign_mask
#define ONE         v_erff_data.one
#define MID_BOUND   v_erff_data.mid_bound
#define SAT_BOUND   v_erff_data.sat_bound
#define CLAMP_MAX   v_erff_data.clamp_max
#define MID_CENTER  v_erff_data.mid_center
#define TAIL_CENTER v_erff_data.tail_center
#define INV_LN2     v_erff_data.inv_ln2
#define LN2_HI      v_erff_data.ln2_hi
#define LN2_LO      v_erff_data.ln2_lo
#define MAGIC_ROUND v_erff_data.magic_round

static inline ALM_ALWAYS_INLINE v_f32x8_t
eval_erf_small(v_f32x8_t xc, v_f32x8_t z)
{
    v_f32x8_t z2    = _mm256_mul_ps(z, z);
    v_f32x8_t z4    = _mm256_mul_ps(z2, z2);
    v_f32x8_t s01   = _mm256_fmadd_ps(z, v_erff_data.poly_small[1], v_erff_data.poly_small[0]);
    v_f32x8_t s23   = _mm256_fmadd_ps(z, v_erff_data.poly_small[3], v_erff_data.poly_small[2]);
    v_f32x8_t s45   = _mm256_fmadd_ps(z, v_erff_data.poly_small[5], v_erff_data.poly_small[4]);
    v_f32x8_t s03   = _mm256_fmadd_ps(z2, s23, s01);
    v_f32x8_t s46   = _mm256_fmadd_ps(z2, v_erff_data.poly_small[6], s45);
    v_f32x8_t spoly = _mm256_fmadd_ps(z4, s46, s03);
    return _mm256_fmadd_ps(xc, spoly, xc);
}

static inline ALM_ALWAYS_INLINE v_f32x8_t
eval_erf_mid(v_f32x8_t ax)
{
    v_f32x8_t u        = _mm256_sub_ps(ax, MID_CENTER);
    v_f32x8_t u2       = _mm256_mul_ps(u, u);
    v_f32x8_t u4       = _mm256_mul_ps(u2, u2);
    v_f32x8_t e01      = _mm256_fmadd_ps(u, v_erff_data.poly_mid[1], v_erff_data.poly_mid[0]);
    v_f32x8_t e23      = _mm256_fmadd_ps(u, v_erff_data.poly_mid[3], v_erff_data.poly_mid[2]);
    v_f32x8_t e45      = _mm256_fmadd_ps(u, v_erff_data.poly_mid[5], v_erff_data.poly_mid[4]);
    v_f32x8_t e03      = _mm256_fmadd_ps(u2, e23, e01);
    v_f32x8_t e46      = _mm256_fmadd_ps(u2, v_erff_data.poly_mid[6], e45);
    v_f32x8_t erfc_est = _mm256_fmadd_ps(u4, e46, e03);
    return _mm256_sub_ps(ONE, erfc_est);
}

static inline ALM_ALWAYS_INLINE v_f32x8_t
eval_erf_tail(v_f32x8_t xc, v_f32x8_t z)
{
    v_f32x8_t u   = _mm256_sub_ps(xc, TAIL_CENTER);
    v_f32x8_t u2  = _mm256_mul_ps(u, u);
    v_f32x8_t u4  = _mm256_mul_ps(u2, u2);
    v_f32x8_t e01 = _mm256_fmadd_ps(u, v_erff_data.poly_tail[1], v_erff_data.poly_tail[0]);
    v_f32x8_t e23 = _mm256_fmadd_ps(u, v_erff_data.poly_tail[3], v_erff_data.poly_tail[2]);
    v_f32x8_t e45 = _mm256_fmadd_ps(u, v_erff_data.poly_tail[5], v_erff_data.poly_tail[4]);
    v_f32x8_t e03 = _mm256_fmadd_ps(u2, e23, e01);
    v_f32x8_t e46 = _mm256_fmadd_ps(u2, v_erff_data.poly_tail[6], e45);
    v_f32x8_t t   = _mm256_sub_ps(_mm256_fmadd_ps(u4, e46, e03), z);

    v_f32x8_t qf = _mm256_sub_ps(_mm256_fmadd_ps(t, INV_LN2, MAGIC_ROUND), MAGIC_ROUND);
    __m256i   qi = _mm256_cvttps_epi32(qf);

    v_f32x8_t r  = _mm256_fmadd_ps(qf, LN2_HI, t);
    r            = _mm256_fmadd_ps(qf, LN2_LO, r);

    v_f32x8_t r2    = _mm256_mul_ps(r, r);
    v_f32x8_t r4    = _mm256_mul_ps(r2, r2);
    v_f32x8_t p23   = _mm256_fmadd_ps(r, v_erff_data.poly_exp[1], v_erff_data.poly_exp[0]);
    v_f32x8_t p45   = _mm256_fmadd_ps(r, v_erff_data.poly_exp[3], v_erff_data.poly_exp[2]);
    v_f32x8_t p26   = _mm256_fmadd_ps(r4, v_erff_data.poly_exp[4], _mm256_fmadd_ps(r2, p45, p23));
    v_f32x8_t epoly = _mm256_fmadd_ps(p26, r2, _mm256_add_ps(r, ONE));

    v_f32x8_t scale = _mm256_castsi256_ps(
        _mm256_slli_epi32(_mm256_add_epi32(qi, _mm256_set1_epi32(127)), 23));

    return _mm256_fnmadd_ps(epoly, scale, ONE);
}

static inline ALM_ALWAYS_INLINE v_f32x8_t
clamp_quiet_max(v_f32x8_t ax)
{
    /* Quiet unordered compare maps both |x| > 4.0f and qNaN to 4.0f without raising FE_INVALID */
    v_f32x8_t oob = _mm256_cmp_ps(ax, CLAMP_MAX, _CMP_NLE_UQ);
    return _mm256_blendv_ps(ax, CLAMP_MAX, oob);
}

v_f32x8_t
ALM_PROTO_OPT(vrs8_erff)(v_f32x8_t _x)
{
    v_f32x8_t sign     = _mm256_and_ps(_x, SIGN_MASK);
    v_f32x8_t ax       = _mm256_andnot_ps(SIGN_MASK, _x);
    v_f32x8_t is_small = _mm256_cmp_ps(ax, ONE, _CMP_LT_OQ);
    int       mask     = _mm256_movemask_ps(is_small);

    /* Fast path 1: all 8 lanes have |x| < 1.0f (ordered compare excludes NaN/Inf) */
    if (mask == 0xFF) {
        return eval_erf_small(_x, _mm256_mul_ps(_x, _x));
    }

    if (mask == 0) {
        /* Fast path 2: all 8 lanes in [1.0f, 1.65f) (ordered compare excludes NaN/Inf) */
        if (_mm256_movemask_ps(_mm256_cmp_ps(ax, MID_BOUND, _CMP_LT_OQ)) == 0xFF) {
            return _mm256_or_ps(eval_erf_mid(ax), sign);
        }

        /* Fast path 3: all 8 lanes >= 3.92f including +-Inf (ordered compare excludes NaN) */
        if (_mm256_movemask_ps(_mm256_cmp_ps(ax, SAT_BOUND, _CMP_GE_OQ)) == 0xFF) {
            return _mm256_or_ps(ONE, sign);
        }

        v_f32x8_t xc     = clamp_quiet_max(ax);
        v_f32x8_t res    = eval_erf_tail(xc, _mm256_mul_ps(xc, xc));
        v_f32x8_t is_nan = _mm256_cmp_ps(_x, _x, _CMP_UNORD_Q);
        res              = _mm256_or_ps(res, sign);
        return _mm256_blendv_ps(res, _mm256_add_ps(_x, _x), is_nan);
    }

    /* Mixed lanes: combine small and tail evaluations */
    v_f32x8_t xc     = clamp_quiet_max(ax);
    v_f32x8_t z      = _mm256_mul_ps(xc, xc);
    v_f32x8_t res    = _mm256_blendv_ps(eval_erf_tail(xc, z), eval_erf_small(xc, z), is_small);
    v_f32x8_t is_nan = _mm256_cmp_ps(_x, _x, _CMP_UNORD_Q);
    res              = _mm256_or_ps(res, sign);
    return _mm256_blendv_ps(res, _mm256_add_ps(_x, _x), is_nan);
}
