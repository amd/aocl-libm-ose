/*
 * Copyright (C) 2019-2026, Advanced Micro Devices. All rights reserved.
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
 * C implementation of exp single precision 256-bit vector version (v8s)
 *
 * Implementation Notes (R20-Shifter V3)
 * -------------------------------------
 * 1. Low-Latency Argument Reduction (Round-to-Nearest via Magic Shifter):
 *      e^x = 2^(x/ln2)
 *      t   = fma(x, 1/ln2, 1.5 * 2^23)
 *      f   = t - 1.5 * 2^23                (exact float nearest integer k)
 *      k   = as_i32(t) - as_i32(1.5*2^23)  (exact int32 k, no vroundps/vcvttps2dq)
 *      r   = x - f * ln2_hi,               r in [-ln(2)/2, +ln(2)/2]
 *
 *    Single-precision ln(2) truncation error grows linearly with k and is
 *    compensated directly in the IEEE-754 mantissa via signed rounding high
 *    multiply (vpmulhrsw with K = 780).
 *
 * 2. Polynomial Evaluation (Estrin-Horner poly5_eh on [-ln(2)/2, +ln(2)/2]):
 *      Degree-5 minimax polynomial with a0 = 1.0f so that expf(+-0.0f) == 1.0f
 *      exact (0 ULP), evaluated as (C * z + B) * z + A with z = r * r
 *      (1 vmulps + 5 vfmadd), achieving < 2.8 ULP across finite FP32 inputs
 *      in round-to-nearest.
 *
 * 3. Hot/Cold Split & Unified Normal + Subnormal Reconstruction:
 *      - Hot path: single range check |x| <= 87.33654022f (non-signaling on NaN).
 *        Zero stack frame, zero spills.
 *      - Cold slow path (noinline, cold): unified vector evaluation for
 *        normal + subnormal lanes in [-103.9720764f, +88.72283173f] (zeroing
 *        normal lanes before vcvtps2dq to avoid spurious MXCSR FE_INVALID),
 *        plus branchless vector special mapping for overflow/+Inf, underflow/-Inf,
 *        and NaN (x + x), with zero scalar libm calls and zero errno writes.
 */

#include <stdint.h>
#include <math.h>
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
    float inv_ln2;
    float shifter;
    float ln2;
    float a0, a1, a2, a3, a4, a5;
    float abs_norm;
    float lo_norm;
    float hi_norm;
    float lo_sub;
    float pos_inf;
    uint32_t abs_mask;
} v_expf_r20_v3_data = {
    .inv_ln2  =  1.4426950408889634f,  /* 1.0f / 0x1.62e43p-1f */
    .shifter  =  12582912.0f,          /* 1.5f * 2^23 = 0x4b400000 */
    .ln2      =  0x1.62e43p-1f,
    .a0       =  1.0f,
    .a1       =  0x1.fffff6p-1f,
    .a2       =  0x1.fffdc6p-2f,
    .a3       =  0x1.555a6ap-3f,
    .a4       =  0x1.573a56p-5f,
    .a5       =  0x1.0fa82ap-7f,
    .abs_norm =  87.33654022f,         /* 0x42aeac4f: fast-path symmetric bound */
    .lo_norm  = -87.33654022f,         /* 0xc2aeac4f: min x with normal expf(x) */
    .hi_norm  =  88.72283173f,         /* 0x42b17217: max x with finite expf(x) */
    .lo_sub   = -103.9720764f,         /* 0xc2cff1b4: min x with non-zero subnormal */
    .pos_inf  =  INFINITY,
    .abs_mask =  0x7fffffffu,
};

#define R20_INV_LN2   v_expf_r20_v3_data.inv_ln2
#define R20_SHIFTER   v_expf_r20_v3_data.shifter
#define R20_LN2       v_expf_r20_v3_data.ln2
#define R20_A0        v_expf_r20_v3_data.a0
#define R20_A1        v_expf_r20_v3_data.a1
#define R20_A2        v_expf_r20_v3_data.a2
#define R20_A3        v_expf_r20_v3_data.a3
#define R20_A4        v_expf_r20_v3_data.a4
#define R20_A5        v_expf_r20_v3_data.a5
#define R20_ABS_NORM  v_expf_r20_v3_data.abs_norm
#define R20_LO_NORM   v_expf_r20_v3_data.lo_norm
#define R20_HI_NORM   v_expf_r20_v3_data.hi_norm
#define R20_LO_SUB    v_expf_r20_v3_data.lo_sub
#define R20_POS_INF   v_expf_r20_v3_data.pos_inf
#define R20_ABS_MASK  v_expf_r20_v3_data.abs_mask
#define R20_COMP_K    780

static inline __m256
r20_poly5_eh(__m256 r)
{
    __m256 z = _mm256_mul_ps(r, r);
    __m256 A = _mm256_fmadd_ps(_mm256_set1_ps(R20_A1), r, _mm256_set1_ps(R20_A0));
    __m256 B = _mm256_fmadd_ps(_mm256_set1_ps(R20_A3), r, _mm256_set1_ps(R20_A2));
    __m256 C = _mm256_fmadd_ps(_mm256_set1_ps(R20_A5), r, _mm256_set1_ps(R20_A4));
    __m256 p = _mm256_fmadd_ps(C, z, B);
    return _mm256_fmadd_ps(p, z, A);
}

static __attribute__((noinline, cold)) __m256
r20_eval_unified_norm_sub(__m256 x, __m256 sub_f)
{
    __m256i sub_i = _mm256_castps_si256(sub_f);

    __m256 sh = _mm256_set1_ps(R20_SHIFTER);
    __m256 t  = _mm256_fmadd_ps(x, _mm256_set1_ps(R20_INV_LN2), sh);
    __m256 f  = _mm256_sub_ps(t, sh);
    __m256i k = _mm256_sub_epi32(_mm256_castps_si256(t), _mm256_castps_si256(sh));
    __m256 r  = _mm256_fnmadd_ps(f, _mm256_set1_ps(R20_LN2), x);

    __m256 p = r20_poly5_eh(r);

    __m256i d = _mm256_mulhrs_epi16(k, _mm256_set1_epi32(R20_COMP_K));
    __m256i d_sext = _mm256_srai_epi32(_mm256_slli_epi32(d, 16), 16);

    /* Apply +149 exponent bias only to subnormal lanes */
    __m256i bias = _mm256_and_si256(sub_i, _mm256_set1_epi32(149));
    __m256i kk = _mm256_add_epi32(k, bias);
    __m256i off = _mm256_add_epi32(_mm256_slli_epi32(kk, 23), d_sext);
    __m256 y_raw = _mm256_castsi256_ps(_mm256_add_epi32(_mm256_castps_si256(p), off));

    /* Zero normal lanes before vcvtps2dq so large normals never raise MXCSR IE */
    __m256 y_for_sub = _mm256_and_ps(y_raw, sub_f);
    __m256 y_sub = _mm256_castsi256_ps(_mm256_cvtps_epi32(y_for_sub));

    return _mm256_blendv_ps(y_raw, y_sub, sub_f);
}

static __attribute__((noinline, cold)) __m256
r20_slow_path(__m256 x)
{
    __m256 sub_f   = _mm256_cmp_ps(x, _mm256_set1_ps(R20_LO_NORM), _CMP_LT_OQ);
    __m256 hi_oob  = _mm256_cmp_ps(x, _mm256_set1_ps(R20_HI_NORM), _CMP_NLE_UQ);
    __m256 lo_spec = _mm256_cmp_ps(x, _mm256_set1_ps(R20_LO_SUB),  _CMP_LT_OQ);
    __m256 spec    = _mm256_or_ps(lo_spec, hi_oob);

    /* Unified path: all 8 lanes in [LO_SUB, HI_NORM] (normal + subnormal, no specials) */
    if (likely(_mm256_testz_ps(spec, spec))) {
        return r20_eval_unified_norm_sub(x, sub_f);
    }

    /* Branchless vector special path: zero scalar calls, zero stack spills, zero errno writes */
    __m256 x_safe   = _mm256_andnot_ps(spec, x);
    __m256 sub_safe = _mm256_andnot_ps(spec, sub_f);
    __m256 res      = r20_eval_unified_norm_sub(x_safe, sub_safe);

    __m256 is_hi    = _mm256_cmp_ps(x, _mm256_set1_ps(R20_HI_NORM), _CMP_GT_OQ);
    __m256 is_nan   = _mm256_cmp_ps(x, x, _CMP_UNORD_Q);
    __m256 spec_val = _mm256_and_ps(is_hi, _mm256_set1_ps(R20_POS_INF));
    spec_val        = _mm256_blendv_ps(spec_val, _mm256_add_ps(x, x), is_nan);

    return _mm256_blendv_ps(res, spec_val, spec);
}

v_f32x8_t
ALM_PROTO_OPT(vrs8_expf)(v_f32x8_t _x)
{
    __m256 x = (__m256)_x;

    /* Single non-signaling range check: |x| <= 87.33654022f (NaN sets oob) */
    __m256 abs_x = _mm256_and_ps(x, _mm256_castsi256_ps(_mm256_set1_epi32((int)R20_ABS_MASK)));
    __m256 oob   = _mm256_cmp_ps(abs_x, _mm256_set1_ps(R20_ABS_NORM), _CMP_NLE_UQ);

    if (unlikely(!_mm256_testz_ps(oob, oob))) {
        return (v_f32x8_t)r20_slow_path(x);
    }

    /* Hot normal path: magic-shifter reduction + poly5_eh + R20 mantissa compensation */
    __m256 sh = _mm256_set1_ps(R20_SHIFTER);
    __m256 t  = _mm256_fmadd_ps(x, _mm256_set1_ps(R20_INV_LN2), sh);
    __m256 f  = _mm256_sub_ps(t, sh);
    __m256i k = _mm256_sub_epi32(_mm256_castps_si256(t), _mm256_castps_si256(sh));
    __m256 r  = _mm256_fnmadd_ps(f, _mm256_set1_ps(R20_LN2), x);

    __m256 p = r20_poly5_eh(r);

    __m256i d = _mm256_mulhrs_epi16(k, _mm256_set1_epi32(R20_COMP_K));
    __m256i d_sext = _mm256_srai_epi32(_mm256_slli_epi32(d, 16), 16);
    __m256i off = _mm256_add_epi32(_mm256_slli_epi32(k, 23), d_sext);

    return (v_f32x8_t)_mm256_castsi256_ps(_mm256_add_epi32(_mm256_castps_si256(p), off));
}
