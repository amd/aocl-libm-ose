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

/*
 * float expf(float x)
 *
 * e^x = 2^(n/64) * e^r.  Implementation notes:
 *   1. Reduction: n = round(x*64/ln2) via the FSHIFT float-round trick;
 *                 r = x - n*ln2/64 (one double fma), |r| <= ln2/128;  j = n mod 64.
 *   2. Poly:      e^r = 1 + r + r^2*(1/2 + r/6)   (degree-3 Taylor, Estrin).
 *   3. Scale:     2^(n/64) = 2^(j/64)*2^m by adding (n << 46) into the exponent
 *                 of __two_to_jby64[j];  result = 2^(n/64) * e^r, one round.
 */

#include <libm_util_amd.h>
#include <libm/alm_special.h>
#include <libm_macros.h>
#include <libm/types.h>
#include <libm/typehelper.h>
#include <libm/amd_funcs_internal.h>
#include <libm/compiler.h>
#include <libm/poly.h>

extern const uint64_t __two_to_jby64[];           /* 2^(j/64), j = 0..63 */

#define EXPF_FSHIFT        0x1.8p23f               /* 1.5*2^23 float round-to-int shifter */
#define EXPF_TBLSZ_BY_LN2  0x1.715476p+6f          /* 64/ln2 (float)                */
#define EXPF_LN2_BY_N      0x1.62e42fefa39efp-7    /* ln2/64 (double)               */
#define EXPF_E1            0x1.0000000000000p-1    /* 1/2                           */
#define EXPF_E2            0x1.5555555555555p-3    /* 1/6                           */
#define EXPF_N             64
#define EXPF_ESHIFT        (52 - 6)                /* 46                            */

/* Domain bounds: Max = log(2^128) = 128*ln(2) ~ 88.722839 (0x1.62e43p6f, also
 *                      ~ log(FLT_MAX); tightest float overflow cutoff);
 *                Min = log(2^-150) = -150*ln(2) ~ -103.972077 (-0x1.9fe36ap6f,
 *                      one float step below, for denormal flush to zero). */
#define EXPF_FARG_MIN     -0x1.9fe36ap6f
#define EXPF_FARG_MAX      0x1.62e43p6f
#define EXPF_OFLOW_BITS    0x42b17218u

float
ALM_PROTO_OPT(expf)(float x)
{
    uint32_t ix = asuint32(x);

    if (unlikely((ix & POS_BITSET_F32) >= EXPF_OFLOW_BITS)) {
        if (x != x)
            return x;                             /* NaN */
        if (ix == asuint32(-INFINITY))
            return 0.0f;                          /* -inf -> 0 */
        if (x >= EXPF_FARG_MAX) {
            if (ix == PINFBITPATT_SP32)
                return asfloat(PINFBITPATT_SP32);
            return alm_expf_special(asfloat(PINFBITPATT_SP32), ALM_E_IN_X_INF);
        }
        if (x <= EXPF_FARG_MIN)
            return alm_expf_special(0.0f, ALM_E_IN_X_ZERO);
    }

    float   nf = _LIBM_POLY_FMAF(x, EXPF_TBLSZ_BY_LN2, EXPF_FSHIFT);
    uint32_t n = asuint32(nf);
    int32_t j  = n & (EXPF_N - 1);
    nf -= EXPF_FSHIFT;

    double_t r  = _LIBM_POLY_FMA(-(double_t)nf, EXPF_LN2_BY_N, (double_t)x);

    double_t td = asdouble(__two_to_jby64[j] + ((uint64_t)n << EXPF_ESHIFT));

    double_t a  = 1.0 + r;
    double_t b  = _LIBM_POLY_FMA(r, EXPF_E2, EXPF_E1);
    double_t r2 = r * r;
    double_t y  = _LIBM_POLY_FMA(r2, b, a);

    return (float_t)(td * y);
}
