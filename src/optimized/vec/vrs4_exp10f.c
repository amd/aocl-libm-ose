/*
 * Copyright (C) 2026, Advanced Micro Devices, Inc. All rights reserved.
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
 */

/*
 * Signature:
 *   v_f32x4_t amd_vrs4_exp10f(v_f32x4_t x)   [AVX2, 4 floats]
 *
 * Same table-free fast path as vrs8_exp10f / vrs16_exp10f:
 *   10^x = 2^(x * log2(10)) = 2^n * 2^f,   n = round(x*log2_10),
 *                                          f = x*log2_10 - n,  |f| <= 1/2
 *
 *   1. Split x*log2(10) into integer n and small fraction f (|f| <= 1/2).
 *   2. Approximate 2^f with the same degree-7 polynomial as vrs8/vrs16.
 *   3. Fold 2^n into the polynomial result's biased exponent.
 *
 * Scalar exp10f handles x < -37.93, x >= ~38.53, NaN, and +/-Inf.
 */

#include <immintrin.h>

#include <libm_util_amd.h>
#include <libm/alm_special.h>
#include <libm_macros.h>
#include <libm/types.h>
#include <libm/typehelper.h>
#include <libm/typehelper-vec.h>
#include <libm/amd_funcs_internal.h>
#include <libm/compiler.h>

#define AMD_LIBM_FMA_USABLE 1
#include <libm/poly-vec.h>

static const struct {
    v_f32x4_t neg_arg_max;    /* ~37.93: scalar when x < -neg_arg_max */
    v_f32x4_t pos_arg_max;    /* ~38.53: scalar when x >= pos_arg_max */
    v_f32x4_t log2_10_hi;
    v_f32x4_t log2_10_lo;
    v_f32x4_t huge;
    v_f32x4_t poly[8];        /* 2^f coefficients E0..E7, same literals as vrs8/vrs16 */
} v4_exp10f_data = {
    /*
     * Vector fast-path domain: -neg_arg_max <= x < pos_arg_max
     * (pos_arg_max matches scalar EXP10F_FARG_MAX / log10(FLT_MAX)).
     */
    .neg_arg_max = _MM_SET1_PS4(0x1.2f703p+5f),     /* ~37.93 */
    .pos_arg_max = _MM_SET1_PS4(0x1.344136p5f),     /* ~38.53 = log10(FLT_MAX) */
    .log2_10_hi  = _MM_SET1_PS4(0x1.a934fp+1f),     /* 3.321928024  */
    .log2_10_lo  = _MM_SET1_PS4(0x1.2f346ep-24f),   /* 7.05954e-08  */
    .huge        = _MM_SET1_PS4(0x1.8p+23f),
    .poly = {
        _MM_SET1_PS4(0x1p+0f),           /* 1            */
        _MM_SET1_PS4(0x1.62e43p-1f),     /* ln2          */
        _MM_SET1_PS4(0x1.ebfbep-3f),     /* ln2^2 / 2    */
        _MM_SET1_PS4(0x1.c6b08ep-5f),    /* ln2^3 / 6    */
        _MM_SET1_PS4(0x1.3b2ab6p-7f),    /* ln2^4 / 24   */
        _MM_SET1_PS4(0x1.5d87fep-10f),   /* ln2^5 / 120  */
        _MM_SET1_PS4(0x1.430912p-13f),   /* ln2^6 / 720  */
        _MM_SET1_PS4(0x1.ffcbfcp-17f),   /* ln2^7 / 5040 */
    },
};

#define V4_EXP10F_NEG_ARG_MAX  v4_exp10f_data.neg_arg_max
#define V4_EXP10F_POS_ARG_MAX  v4_exp10f_data.pos_arg_max
#define V4_EXP10F_LOG2_10_HI   v4_exp10f_data.log2_10_hi
#define V4_EXP10F_LOG2_10_LO   v4_exp10f_data.log2_10_lo
#define V4_EXP10F_HUGE         v4_exp10f_data.huge
#define V4_EXP10F_E0           v4_exp10f_data.poly[0]
#define V4_EXP10F_E1           v4_exp10f_data.poly[1]
#define V4_EXP10F_E2           v4_exp10f_data.poly[2]
#define V4_EXP10F_E3           v4_exp10f_data.poly[3]
#define V4_EXP10F_E4           v4_exp10f_data.poly[4]
#define V4_EXP10F_E5           v4_exp10f_data.poly[5]
#define V4_EXP10F_E6           v4_exp10f_data.poly[6]
#define V4_EXP10F_E7           v4_exp10f_data.poly[7]

/*
 * Lanes that need scalar exp10f: x < -37.93 and x >= 38.53, which cover
 * exp10f(x) going to subnormal, underflow, overflow, NaN, +/-Inf.
 *
 * The positive compare is _CMP_NLT_UQ, so x == pos_arg_max (0x421A209B)
 * is included. That input overflows: scalar exp10f returns +Inf. A strict
 * less-than compare would leave it on the fast path, which returns NaN.
 */
static inline ALM_ALWAYS_INLINE v_u32x4_t
vrs4_exp10f_scalar_mask(v_f32x4_t x)
{
    return as_v4_u32_f32(_mm_cmp_ps((__m128)x, (__m128)(-V4_EXP10F_NEG_ARG_MAX), _CMP_LT_OQ))
         | as_v4_u32_f32(_mm_cmp_ps((__m128)x, (__m128)V4_EXP10F_POS_ARG_MAX, _CMP_NLT_UQ));
}

/*
 * Branch-free fast path, no domain checks.  Best accuracy when
 * -neg_arg_max <= x <= neg_arg_max; still used for neg_arg_max < x < pos_arg_max
 * (large normals).  Caller routes x < -neg_arg_max, x >= pos_arg_max, NaN,
 * and +/-Inf to scalar.
 */
static inline ALM_ALWAYS_INLINE v_f32x4_t
vrs4_exp10f_fastpath(v_f32x4_t x)
{
    v_f32x4_t phi = x * V4_EXP10F_LOG2_10_HI;

    v_f32x4_t dn = phi + V4_EXP10F_HUGE;
    v_u32x4_t n  = as_v4_u32_f32(dn);
    dn = dn - V4_EXP10F_HUGE;

    v_f32x4_t e = mul_add(x, V4_EXP10F_LOG2_10_HI, -phi);
    v_f32x4_t f = (phi - dn) + mul_add(x, V4_EXP10F_LOG2_10_LO, e);

    v_f32x4_t poly = POLY_EVAL_7(f,
        V4_EXP10F_E0, V4_EXP10F_E1, V4_EXP10F_E2, V4_EXP10F_E3,
        V4_EXP10F_E4, V4_EXP10F_E5, V4_EXP10F_E6, V4_EXP10F_E7);

    return as_v4_f32_u32(as_v4_u32_f32(poly) + (n << 23));
}

#define SCALAR_EXP10F ALM_PROTO_OPT(exp10f)

/*
 * amd_vrs4_exp10f (__m128): four IEEE-754 floats per register.
 * Runs the vrs8/vrs16 fast path on all lanes; lanes outside the finite
 * primary range are fixed up via scalar exp10f.
 */
v_f32x4_t
ALM_PROTO_OPT(vrs4_exp10f)(v_f32x4_t x)
{
    v_f32x4_t result = vrs4_exp10f_fastpath(x);
    v_u32x4_t k_scalar = vrs4_exp10f_scalar_mask(x);

    if (unlikely(any_v4_u32_loop(k_scalar))) {
        return call_v4_f32(SCALAR_EXP10F, x, result, k_scalar);
    }

    return result;
}
