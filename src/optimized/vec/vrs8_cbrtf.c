/*
 * Copyright (C) 2026, Advanced Micro Devices. All rights reserved.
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
 * Vector single-precision cube root (8-lane AVX2/FMA)
 *
 * Signature:
 *   v_f32x8_t amd_vrs8_cbrtf(v_f32x8_t x)
 *
 * Algorithm:
 *   1. Decompose |x| = m * 2^e with m in [1, 2), e = exp_biased - 127.
 *      Let u = exp_biased - 1 in [0, 253]; compute q = u / 3 and r = u % 3
 *      via exact 16-bit unsigned high-multiply (vpmulhuw by 21846).
 *      Then |x| = (m * 2^r) * 2^(3*(q - 42)), where M = m * 2^r is exact.
 *   2. Approximate w0 ~= m^(-1/3) on [1, 2] with a degree-4 Estrin polynomial
 *      (max relative error ~4.5e-5), then form y0 = (m * w0) * (w0 * 2^(r/3))
 *      and g = (1/3 * 2^(-2r/3)) * w0^2 ~= 1 / (3 * y0^2).
 *   3. Perform 1 division-free self-correcting Newton-Raphson step directly on y0:
 *      y1 = y0 + g * (M - y0^3) = fmadd(g, fnmadd(y0*y0, y0, M), y0).
 *   4. Scale by 2^(q - 42 + exp_adj) via exponent bit addition and restore sign.
 *   5. Subnormals are handled 100% vectorially by scaling by 2^24 (exp_adj = -8).
 *      +/-0, +/-Inf, and NaN are handled branchlessly in the special path.
 */

#include <immintrin.h>
#include <stdint.h>
#include <libm_util_amd.h>
#include <libm/alm_special.h>
#include <libm_macros.h>
#include <libm/types.h>
#include <libm/typehelper.h>
#include <libm/typehelper-vec.h>
#include <libm/amd_funcs_internal.h>
#include <libm/compiler.h>

static inline ALM_ALWAYS_INLINE __m256
vrs8_cbrtf_core_vec(__m256i ux_abs, __m256i sign, __m256i exp_adj)
{
    const __m256i mant_mask = _mm256_set1_epi32(0x007fffff);
    const __m256i one_exp   = _mm256_set1_epi32(0x3f800000);

    /* u = exp_biased - 1 in [0, 253]; exact q = u / 3 via vpmulhuw(u, 21846) */
    __m256i exp_b = _mm256_srli_epi32(ux_abs, 23);
    __m256i u     = _mm256_sub_epi32(exp_b, _mm256_set1_epi32(1));
    __m256i q     = _mm256_mulhi_epu16(u, _mm256_set1_epi32(21846));
    __m256i q3    = _mm256_add_epi32(q, _mm256_slli_epi32(q, 1));
    __m256i r     = _mm256_sub_epi32(u, q3); /* r in {0, 1, 2} */

    /* 1-cycle in-lane lookup tables for 2^(r/3) and 1 / (3 * 2^(2r/3)) */
    const __m256 cbrt2_tbl = _mm256_setr_ps(
        1.0f, 1.2599210498948732f, 1.5874010519681994f, 0.0f,
        1.0f, 1.2599210498948732f, 1.5874010519681994f, 0.0f);
    const __m256 inv3s2_tbl = _mm256_setr_ps(
        0.333333343f, 0.209986836f, 0.132283422f, 0.0f,
        0.333333343f, 0.209986836f, 0.132283422f, 0.0f);
    __m256 scale_r = _mm256_permutevar_ps(cbrt2_tbl, r);
    __m256 inv3s2  = _mm256_permutevar_ps(inv3s2_tbl, r);

    /* Mantissa m in [1, 2) and exact M = m * 2^r in [1, 8) */
    __m256i m_bits = _mm256_or_si256(_mm256_and_si256(ux_abs, mant_mask), one_exp);
    __m256  m      = _mm256_castsi256_ps(m_bits);
    __m256  M      = _mm256_castsi256_ps(
        _mm256_add_epi32(m_bits, _mm256_slli_epi32(r, 23)));

    /* Degree-4 Estrin polynomial for w0 ~= m^(-1/3) on [1, 2] */
    __m256 m2  = _mm256_mul_ps(m, m);
    __m256 p01 = _mm256_fmadd_ps(_mm256_set1_ps(-1.16239736f), m,
                                 _mm256_set1_ps(1.66627874f));
    __m256 p23 = _mm256_fmadd_ps(_mm256_set1_ps(-0.216361855f), m,
                                 _mm256_set1_ps(0.684652708f));
    __m256 p24 = _mm256_fmadd_ps(_mm256_set1_ps(0.027782801f), m2, p23);
    __m256 w0  = _mm256_fmadd_ps(p24, m2, p01);

    /* Self-correcting division-free Newton-Raphson step on y0 = m^(1/3) * 2^(r/3) */
    __m256 w2    = _mm256_mul_ps(w0, w0);
    __m256 y0    = _mm256_mul_ps(_mm256_mul_ps(m, w0), _mm256_mul_ps(w0, scale_r));
    __m256 g     = _mm256_mul_ps(inv3s2, w2);
    __m256 y0_sq = _mm256_mul_ps(y0, y0);
    __m256 res   = _mm256_fnmadd_ps(y0_sq, y0, M);
    __m256 y     = _mm256_fmadd_ps(g, res, y0);

    /* Scale by 2^(q - 42 + exp_adj) via exponent bit addition and restore sign */
    __m256i exp_add = _mm256_slli_epi32(
        _mm256_add_epi32(_mm256_sub_epi32(q, _mm256_set1_epi32(42)), exp_adj),
        23);
    __m256i out_u = _mm256_or_si256(
        _mm256_add_epi32(_mm256_castps_si256(y), exp_add), sign);
    return _mm256_castsi256_ps(out_u);
}

v_f32x8_t
ALM_PROTO_OPT(vrs8_cbrtf)(v_f32x8_t x_in)
{
    __m256 x = (__m256)x_in;

    const __m256i sign_mask = _mm256_set1_epi32((int)0x80000000u);
    const __m256i abs_mask  = _mm256_set1_epi32(0x7fffffff);
    const __m256i zero_i    = _mm256_setzero_si256();

    __m256i ux     = _mm256_castps_si256(x);
    __m256i sign   = _mm256_and_si256(ux, sign_mask);
    __m256i ux_abs = _mm256_and_si256(ux, abs_mask);

    __m256i exp_b          = _mm256_srli_epi32(ux_abs, 23);
    __m256i is_sub_or_zero = _mm256_cmpeq_epi32(exp_b, zero_i);
    __m256i is_inf_or_nan  = _mm256_cmpeq_epi32(exp_b, _mm256_set1_epi32(0xFF));
    __m256i is_special     = _mm256_or_si256(is_sub_or_zero, is_inf_or_nan);

    /* Fast path: all 8 lanes are finite normal floats [FLT_MIN, FLT_MAX] */
    if (likely(_mm256_testz_si256(is_special, is_special))) {
        return (v_f32x8_t)vrs8_cbrtf_core_vec(ux_abs, sign, zero_i);
    }

    /* 100% vectorial special path: scale subnormals by 2^24, adjust exponent by -8 */
    __m256 x_abs    = _mm256_castsi256_ps(ux_abs);
    __m256 x_scaled = _mm256_mul_ps(x_abs, _mm256_set1_ps(0x1.0p+24f));
    __m256i ux_work = _mm256_castps_si256(
        _mm256_blendv_ps(x_abs, x_scaled, _mm256_castsi256_ps(is_sub_or_zero)));
    __m256i exp_adj = _mm256_and_si256(is_sub_or_zero, _mm256_set1_epi32(-8));

    __m256 res = vrs8_cbrtf_core_vec(ux_work, sign, exp_adj);

    /* Preserve +/-0 bit-for-bit, preserve +/-Inf, quieten sNaN via x + x */
    __m256i is_zero = _mm256_cmpeq_epi32(ux_abs, zero_i);
    res = _mm256_blendv_ps(res, x, _mm256_castsi256_ps(is_zero));
    res = _mm256_blendv_ps(res, _mm256_add_ps(x, x),
                           _mm256_castsi256_ps(is_inf_or_nan));

    return (v_f32x8_t)res;
}
