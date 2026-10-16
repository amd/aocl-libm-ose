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
AVX-512 implementation of the array version of Linearfrac

Signature:
    void vrsa_linearfracf(int length, const float *a, const float *b, float scalea, float shifta, float scaleb, float shiftb, float *result)

Implementation notes:

    Linearfrac function performs a linear fraction transformation of vector a by vector b
    with scalar parameters
    y[i] = (scalea*a[i]+shifta)/(scaleb*b[i]+shiftb)

    AVX-512 form of the 256-bit vectormath/vrsa_linearfracf.c. It processes 16
    floats per iteration in a __m512 instead of 8 in a __m256. The arithmetic is
    the same lane-wise sequence - one FMA for the numerator, one FMA for the
    denominator and a true divide - so the results are bitwise identical to the
    AVX2 path.

    When scaleb is +/-0 and shiftb is 1 the denominator is a constant 1 and the
    divide is skipped, matching the AVX2 fast path.

    The tail uses a __mmask16 (the direct k-register equivalent of the AVX2
    vmaskmov tail), so only the trailing lanes are loaded and stored and the
    wrapper stays safe when the caller passes result == a or result == b.
    The tail divide is masked so lanes past 'length' raise no FE_DIVBYZERO or
    FE_INVALID from shifta / shiftb. The tail FMAs are not masked, so a +/-Inf
    scalea or scaleb still raises FE_INVALID from 0 * Inf in those lanes.

*/

#include <libm_macros.h>
#include <immintrin.h>
#include <libm/amd_funcs_internal.h>
#include <libm_util_amd.h>
#include <libm/typehelper.h>
#include <libm/compiler.h>

void ALM_PROTO_OPT(vrsa_linearfracf)(int length, const float *a, const float *b, float scalea, float shifta, float scaleb, float shiftb, float *result)
{
    /* Empty/negative length */
    if (unlikely(length <= 0))
        return;

    int remainder;
    int j = 0;
    uint32_t scaleb_u = asuint32(scaleb);
    uint32_t shiftb_u = asuint32(shiftb);

    /* Special case where scaleb = +/-0 and shiftb = 1
       In this case,
       Output = (scalea * a + shifta) / (scaleb * b + shiftb)
              = (scalea * a + shifta) / (+/-0 * b + 1)
              = (scalea * a + shifta) / 1
              = (scalea * a + shifta)
    */
    if (((scaleb_u & ~SIGNBIT_SP32) == 0) && (shiftb_u == POS_ONE_F32))
    {
        /* Broadcast scalar values scalea and shifta to vectors */
        __m512 scalea_v = _mm512_set1_ps(scalea);
        __m512 shifta_v = _mm512_set1_ps(shifta);
        __m512 a_v;
        __m512 transa;

        if (likely(length >= FLOAT_ELEMENTS_512_BIT))
        {
            for (j = 0; j <= length - FLOAT_ELEMENTS_512_BIT; j += FLOAT_ELEMENTS_512_BIT)
            {
                a_v = _mm512_loadu_ps(&a[j]);
                /* transa = (a * scalea) + shifta */
                transa = _mm512_fmadd_ps(scalea_v, a_v, shifta_v);
                _mm512_storeu_ps(&result[j], transa);
            }
        }

        remainder = length - j;
        if (remainder != 0)
        {
            __mmask16 mask = (__mmask16)(0xFFFF >> (FLOAT_ELEMENTS_512_BIT - remainder));
            a_v = _mm512_maskz_loadu_ps(mask, &a[j]);
            /* transa = (a * scalea) + shifta */
            transa = _mm512_fmadd_ps(scalea_v, a_v, shifta_v);
            _mm512_mask_storeu_ps(&result[j], mask, transa);
        }
    }
    else
    {
        /* Broadcast scalar values scalea, scaleb, shifta and shiftb to vectors*/
        __m512 scalea_v = _mm512_set1_ps(scalea);
        __m512 scaleb_v = _mm512_set1_ps(scaleb);
        __m512 shifta_v = _mm512_set1_ps(shifta);
        __m512 shiftb_v = _mm512_set1_ps(shiftb);
        __m512 a_v;
        __m512 b_v;
        __m512 transa;
        __m512 transb;
        __m512 result_v;

        if (likely(length >= FLOAT_ELEMENTS_512_BIT))
        {
            for (j = 0; j <= length - FLOAT_ELEMENTS_512_BIT; j += FLOAT_ELEMENTS_512_BIT)
            {
                a_v = _mm512_loadu_ps(&a[j]);
                b_v = _mm512_loadu_ps(&b[j]);
                /* transa = (a * scalea) + shifta */
                transa = _mm512_fmadd_ps(scalea_v, a_v, shifta_v);
                /* transb = (b * scaleb) + shiftb */
                transb = _mm512_fmadd_ps(scaleb_v, b_v, shiftb_v);
                /* result = (transa / transb) = ((a * scalea) + shifta) / ((b * scaleb) + shiftb)*/
                result_v = _mm512_div_ps(transa, transb);
                _mm512_storeu_ps(&result[j], result_v);
            }
        }

        remainder = length - j;
        if (remainder != 0)
        {
            __mmask16 mask = (__mmask16)(0xFFFF >> (FLOAT_ELEMENTS_512_BIT - remainder));
            a_v = _mm512_maskz_loadu_ps(mask, &a[j]);
            b_v = _mm512_maskz_loadu_ps(mask, &b[j]);
            /* transa = (a * scalea) + shifta */
            transa = _mm512_fmadd_ps(scalea_v, a_v, shifta_v);
            /* transb = (b * scaleb) + shiftb */
            transb = _mm512_fmadd_ps(scaleb_v, b_v, shiftb_v);
            /* result = (transa / transb) = ((a * scalea) + shifta) / ((b * scaleb) + shiftb)*/
            result_v = _mm512_maskz_div_ps(mask, transa, transb);
            _mm512_mask_storeu_ps(&result[j], mask, result_v);
        }
    }
}
