/*
 * Copyright (C) 2026 Advanced Micro Devices, Inc. All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without modification,
 * are permitted provided that the following conditions are met:
 * 1. Redistributions of source code must retain the above copyright notice,
 *    this list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright notice,
 *    this list of conditions and the following disclaimer in the documentation
 *    and/or other materials provided with the distribution.
 * 3. Neither the name of the copyright holder nor the names of its contributors
 *    may be used to endorse or promote products derived from this software
 *    without specific prior written permission.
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

/********************************************
 * ---------------------
 * Signature
 * ---------------------
 * void vrda_linearfrac(int length, const double *a, const double *b, double scalea,
 *                      double shifta, double scaleb, double shiftb, double *result)
 *
 * vrda_linearfrac() computes the linear fraction transformation for 'length'
 * number of elements present in the 'a' and 'b' arrays.
 * The corresponding output is stored in the 'result' array.
 *
 * Computation: result[i] = (scalea * a[i] + shifta) / (scaleb * b[i] + shiftb)
 *
 * ---------------------
 * Implementation Notes
 * ---------------------
 *
 * AVX-512 form of the 256-bit vectormath/vrda_linearfrac.c. It processes 8
 * doubles per iteration in a __m512d instead of 4 in a __m256d. The arithmetic
 * is the same lane-wise sequence - one FMA for the numerator, one FMA for the
 * denominator and a true divide - so the results are bitwise identical to the
 * AVX2 path.
 *
 * Special Case Optimization (when scaleb = +/-0 and shiftb = 1):
 *     In this case, the denominator becomes (0 * b + 1) = 1
 *     So the computation simplifies to: result[i] = (scalea * a[i] + shifta)
 *     and the divide is skipped altogether.
 *
 * The tail is a single __mmask8 load/FMA/store, so result may alias a or b.
 * Its divide is masked so lanes past 'length' raise no FE_DIVBYZERO or
 * FE_INVALID from shifta / shiftb. The tail FMAs are not masked, so a +/-Inf
 * scalea or scaleb still raises FE_INVALID from 0 * Inf in those lanes.
 *
 * vrd8_linearfrac / vrd4_linearfrac are not called: they always evaluate the
 * denominator, so they cannot express the fast path above.
 */

#include <libm_macros.h>
#include <immintrin.h>
#include <libm/amd_funcs_internal.h>
#include <libm_util_amd.h>
#include <libm/types.h>
#include <libm/typehelper.h>
#include <libm/typehelper-vec.h>
#include <libm/compiler.h>

void ALM_PROTO_OPT(vrda_linearfrac)(int length, const double *a, const double *b,
                                    double scalea, double shifta, double scaleb,
                                    double shiftb, double *result)
{
    int remainder;
    int j = 0;
    uint64_t scaleb_u;
    uint64_t shiftb_u;

    if (unlikely(length <= 0))
        return;

    scaleb_u = asuint64(scaleb);
    shiftb_u = asuint64(shiftb);

    /* (scaleb_u & ~SIGNBIT_DP64) == 0: |scaleb| is zero (±0). */
    /* shiftb_u == POS_ONE_F64: shiftb is +1.0, so denom = (±0)*b + 1 = 1. */
    if (((scaleb_u & ~SIGNBIT_DP64) == 0) && (shiftb_u == POS_ONE_F64))
    {
        __m512d scalea_v = _mm512_set1_pd(scalea);
        __m512d shifta_v = _mm512_set1_pd(shifta);
        __m512d a_v;
        __m512d transa;

        if (likely(length >= DOUBLE_ELEMENTS_512_BIT))
        {
            for (j = 0; j <= length - DOUBLE_ELEMENTS_512_BIT; j += DOUBLE_ELEMENTS_512_BIT)
            {
                a_v = _mm512_loadu_pd(&a[j]);
                transa = _mm512_fmadd_pd(scalea_v, a_v, shifta_v);
                _mm512_storeu_pd(&result[j], transa);
            }
        }

        remainder = length - j;
        if (remainder != 0)
        {
            __mmask8 mask = (__mmask8)(0xFF >> (DOUBLE_ELEMENTS_512_BIT - remainder));
            a_v = _mm512_maskz_loadu_pd(mask, &a[j]);
            transa = _mm512_fmadd_pd(scalea_v, a_v, shifta_v);
            _mm512_mask_storeu_pd(&result[j], mask, transa);
        }
    }
    else
    {
        __m512d scalea_v = _mm512_set1_pd(scalea);
        __m512d scaleb_v = _mm512_set1_pd(scaleb);
        __m512d shifta_v = _mm512_set1_pd(shifta);
        __m512d shiftb_v = _mm512_set1_pd(shiftb);
        __m512d a_v;
        __m512d b_v;
        __m512d transa;
        __m512d transb;
        __m512d result_v;

        if (likely(length >= DOUBLE_ELEMENTS_512_BIT))
        {
            for (j = 0; j <= length - DOUBLE_ELEMENTS_512_BIT; j += DOUBLE_ELEMENTS_512_BIT)
            {
                a_v = _mm512_loadu_pd(&a[j]);
                b_v = _mm512_loadu_pd(&b[j]);
                transa = _mm512_fmadd_pd(scalea_v, a_v, shifta_v);
                transb = _mm512_fmadd_pd(scaleb_v, b_v, shiftb_v);
                result_v = _mm512_div_pd(transa, transb);
                _mm512_storeu_pd(&result[j], result_v);
            }
        }

        remainder = length - j;
        if (remainder != 0)
        {
            __mmask8 mask = (__mmask8)(0xFF >> (DOUBLE_ELEMENTS_512_BIT - remainder));
            a_v = _mm512_maskz_loadu_pd(mask, &a[j]);
            b_v = _mm512_maskz_loadu_pd(mask, &b[j]);
            transa = _mm512_fmadd_pd(scalea_v, a_v, shifta_v);
            transb = _mm512_fmadd_pd(scaleb_v, b_v, shiftb_v);
            result_v = _mm512_maskz_div_pd(mask, transa, transb);
            _mm512_mask_storeu_pd(&result[j], mask, result_v);
        }
    }
}
