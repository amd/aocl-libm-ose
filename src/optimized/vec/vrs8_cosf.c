/*
 * Copyright (C) 2008-2026 Advanced Micro Devices, Inc. All rights reserved.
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

#include <stdint.h>
#include <immintrin.h>

#include <libm_util_amd.h>
#include <libm/alm_special.h>
#include <libm_macros.h>
#include <libm/types.h>
#include <libm/typehelper.h>
#include <libm/typehelper-vec.h>
#include <libm/amd_funcs_internal.h>
#include <libm/compiler.h>

static inline __m256
cosf_c(float x)
{
    return _mm256_set1_ps(x);
}

static inline __m256
cosf_fma8(__m256 a, __m256 b, __m256 d)
{
    return _mm256_fmadd_ps(a, b, d);
}

static inline __m256d
cos_f64_4(__m256d x)
{
    const __m256d invpi = _mm256_set1_pd(0.31830988618379067154);
    const __m256d magic = _mm256_set1_pd(0x1.8p52);
    const __m256d half  = _mm256_set1_pd(0.5);
    const __m256d pi1   = _mm256_set1_pd(-3.1415926535897931160e+00);
    const __m256d pi2   = _mm256_set1_pd(-1.2246467991473531772e-16);

    const __m256d ax  = _mm256_and_pd(x, _mm256_castsi256_pd(_mm256_set1_epi64x(0x7fffffffffffffffLL)));
    const __m256d t   = _mm256_fmadd_pd(ax, invpi, half);
    const __m256d idx = _mm256_add_pd(t, magic);
    const __m256d n   = _mm256_sub_pd(_mm256_sub_pd(idx, magic), half);
    __m256d r         = _mm256_fmadd_pd(n, pi1, ax);
    r                 = _mm256_fmadd_pd(n, pi2, r);

    const __m256d z    = _mm256_mul_pd(r, r);
    const __m256d p    = _mm256_fmadd_pd(_mm256_set1_pd( 8.33301855357311549e-03), z,
                                         _mm256_set1_pd(-1.66666572699356724e-01));
    const __m256d q    = _mm256_fmadd_pd(_mm256_set1_pd( 2.59983053702040608e-06), z,
                                         _mm256_set1_pd(-1.98065859015858020e-04));
    const __m256d corr = _mm256_fmadd_pd(q, _mm256_mul_pd(z, z), p);
    const __m256d y    = _mm256_fmadd_pd(_mm256_mul_pd(r, z), corr, r);

    const __m256d parity = _mm256_castsi256_pd(_mm256_slli_epi64(_mm256_castpd_si256(idx), 63));
    return _mm256_xor_pd(y, parity);
}

static __attribute__((noinline, cold)) __m256
cosf_fallback_f64_or_scalar(__m256 x)
{
    const __m256 abs_x   = _mm256_and_ps(x, _mm256_castsi256_ps(_mm256_set1_epi32(0x7fffffff)));
    const __m256 too_big = _mm256_cmp_ps(abs_x, cosf_c(0x1p27f), _CMP_NLE_UQ);

    if (unlikely(!_mm256_testz_ps(too_big, too_big))) {
        _Alignas(32) float in[8], out[8];
        _mm256_store_ps(in, x);
        for (int i = 0; i < 8; i++) {
            out[i] = ALM_PROTO_OPT(cosf)(in[i]);
        }
        return _mm256_load_ps(out);
    }

    const __m256d lo = cos_f64_4(_mm256_cvtps_pd(_mm256_castps256_ps128(x)));
    const __m256d hi = cos_f64_4(_mm256_cvtps_pd(_mm256_extractf128_ps(x, 1)));
    const __m128 slo = _mm256_cvtpd_ps(lo);
    const __m128 shi = _mm256_cvtpd_ps(hi);
    return _mm256_insertf128_ps(_mm256_castps128_ps256(slo), shi, 1);
}

v_f32x8_t
ALM_PROTO_OPT(vrs8_cosf)(v_f32x8_t _x)
{
    const __m256 x = (__m256)_x;

    const __m256 abs_x = _mm256_and_ps(x, _mm256_castsi256_ps(_mm256_set1_epi32(0x7fffffff)));
    const __m256 oob   = _mm256_cmp_ps(abs_x, cosf_c(0x1p20f), _CMP_NLE_UQ);
    if (unlikely(!_mm256_testz_ps(oob, oob))) {
        return (v_f32x8_t)cosf_fallback_f64_or_scalar(x);
    }

    const __m256 t     = cosf_fma8(abs_x, cosf_c(0x1.45f306p-2f), cosf_c(0.5f));
    const __m256 index = _mm256_add_ps(t, cosf_c(0x1.8p23f));
    const __m256 n     = _mm256_sub_ps(_mm256_sub_ps(index, cosf_c(0x1.8p23f)), cosf_c(0.5f));

    __m256 r = cosf_fma8(n, cosf_c(-0x1.921fb6p1f), abs_x);
    r        = cosf_fma8(n, cosf_c( 0x1.777a5cp-24f), r);
    r        = cosf_fma8(n, cosf_c( 0x1.ee59dap-49f), r);

    const __m256 z = _mm256_mul_ps(r, r);
    __m256 poly    = cosf_fma8(cosf_c(0x1.5b2e76p-19f), z, cosf_c(-0x1.9f42eap-13f));
    poly           = cosf_fma8(poly, z, cosf_c(0x1.110df4p-7f));
    poly           = cosf_fma8(poly, z, cosf_c(-0x1.555548p-3f));
    const __m256 y = cosf_fma8(_mm256_mul_ps(r, z), poly, r);

    const __m256 parity = _mm256_castsi256_ps(_mm256_slli_epi32(_mm256_castps_si256(index), 31));

    return (v_f32x8_t)_mm256_xor_ps(y, parity);
}
