/*
 * Copyright (C) 2021-2026 Advanced Micro Devices, Inc. All rights reserved.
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
 * ISO-IEC-10967-2: Elementary Numerical Functions
 * Signature:
 *   double exp10(double x)
 *
 * Spec:
 *   exp10(x) = 10ˣ
 *   exp10(1) = 10
 *   exp10(0) = 1
 *   exp10(inf) = +inf
 *   exp10(-inf) = 0
 *   exp10(+/-NAN) = +/- NAN
 *
 *
 *   exp10(x) overflows
 *   if (approximately) x > log10(DBL_MAX) i.e., 308.25
 *
 *   exp10(x) underflows
 *   if (approximately) x < EXP10_ARG_MINF i.e., -323.607
 */

/*
 * Implementation Notes
 * ----------------------
 * 0. Choosing N = 64
 *
 * 1. Argument Reduction:
 *      10^(x)   =   2^(x/log10(2)) = 2^(x*(N/log10(2))/N)      --- (1)
 *
 *      Choose 'n' and 'f', such that
 *      x * N/log10(2) = n + f                              --- (2)
 *      | n is integer and |f| <= 1/2N
 *
 *     Choose 'm' and 'j' such that,
 *      n = (N * m) + j                                 --- (3)
 *
 *     From (1), (2) and (3),
 *      10^x = (2^m) * (2^(j/N)) * 10^r
 *
 * 2. Table Lookup
 *      Values of (2^(j/N)) as double-double {head, tail}, j = 0..63
 *
 * 3. Polynomial Evaluation
 *      delta = x - n*(log10(2)/64 head/tail)   (base-10 units, |delta| <= log10(2)/128)
 *      10^delta = 1 + delta*P(delta);  qv = delta*P(delta) = 10^delta - 1
 *      P is a degree-5 minimax of 10^delta with c0=1 fixed, c1..c5 fitted by the minimax
 *      (near ln10^k/k!, not equal to those Taylor terms).
 *
 * 4. Reconstruction (integer exp-add on normal path)
 *      res = head + fma(head, qv, tail);  y = asdouble(exp_delta + asuint64(res))
 *      Fused edge gate: subnormal (m <= -1022) via 2^(m+200)*2^-200;
 *      top (m >= 1023) via 2^(m-200)*2^+200.
 *      Fast +HUGE integer n for all inputs that reach the kernel (including
 *      |x| >= 307 inside the finite range).
 *
 */

#include <libm_util_amd.h>
#include <libm/alm_special.h>
#include <libm_macros.h>
#include <libm/types.h>
#include <libm/typehelper.h>
#include <libm/amd_funcs_internal.h>
#include <libm/compiler.h>
#include <libm/poly.h>

struct exp10_tbl {
    double head, tail;
};

#define EXP10_N 6                   /* table size = 2^N = 64; n = 64*m + j */
#define ALM_EXP10_TBL_SZ  (1 << EXP10_N)
#define EXP10_HUGE_BITS   0x4338000000000000ULL
#define EXP10_DENORM_SPLIT  200

static const struct {
        double           sixtyfour_by_log2_base10;
        double           log2_base10_by_64_h, huge, log2_base10_by_64_t;
        double ALIGN(16) poly[5];
        struct exp10_tbl table[ALM_EXP10_TBL_SZ];
} exp10_data = {
  .sixtyfour_by_log2_base10 = 0x1.a934f0979a371p+7,
  .huge = 0x1.8p+52,
  .log2_base10_by_64_h = -0x1.344135p-8,
  .log2_base10_by_64_t = -0x1.3ef3fde623e25p-37,
        /* Degree-5 minimax of 10^r on |r| <= log10(2)/128:
         *   10^r = 1 + r*(c1 + c2 r + c3 r^2 + c4 r^3 + c5 r^4)
         * c0=1 fixed; c1..c5 fitted by the minimax.  Near ln10^k/k!, not exact. */
        .poly = {
                0x1.26bb1bbb55515p1,   /* c1 ~ ln10          */
                0x1.53524c73cd267p1,   /* c2 ~ ln10^2/2      */
                0x1.0470591e38808p1,   /* c3 ~ ln10^3/6      */
                0x1.2bd77b604db7bp0,   /* c4 ~ ln10^4/24     */
                0x1.142709cd6a95dp-1,  /* c5 ~ ln10^5/120    */
        },

        .table = {
#if EXP10_N == 6
#include "data/_exp_tbl_64_2field.data"
#endif
        },
};

#define T10_C0  exp10_data.poly[0]
#define T10_C1  exp10_data.poly[1]
#define T10_C2  exp10_data.poly[2]
#define T10_C3  exp10_data.poly[3]
#define T10_C4  exp10_data.poly[4]

#define ALM_EXP10_SHIFT             exp10_data.huge
#define ALM_LOG2_BASE10_BY_64_HEAD  exp10_data.log2_base10_by_64_h
#define ALM_LOG2_BASE10_BY_64_TAIL  exp10_data.log2_base10_by_64_t
#define SIXTYFOUR_BY_LOG2_BASE10    exp10_data.sixtyfour_by_log2_base10
#define ALM_EXP10_TBL_DATA          exp10_data.table

#define ARG_MAX         0x4073300000000000U
#define ARG_MIN         0x3c00000000000000U
#define EXP10_ARG_MINF  -0x1.439b746e36b52p+8 /* log10(2^-1075): 10^x rounds to +0 */
#define EXP10_ARG_MAXF  0x1.34413509f79ffp+8

static inline uint32_t top12(double x)
{
    return (uint32_t)(asuint64(x) >> 52);
}

double
ALM_PROTO_OPT(exp10)(double x) {

    double_t  q, dn, r, qv, th, tl, poly, res;
    int64_t n, j, mexp;
    uint32_t exponent;

    uint64_t ux = asuint64(x);

    exponent = top12(x) & 0x7ff;

    if(unlikely(((ux & ~SIGNBIT_DP64) - ARG_MIN) >= (ARG_MAX - ARG_MIN))) {

        if (exponent - top12(0x1p-54) >= 0x80000000)
            return 1.0;

        if (x != x) {

            if((ux & QNANBITPATT_DP64) == QNANBITPATT_DP64)
                return x;

            return alm_exp_special(asdouble(QNANBITPATT_DP64), ALM_E_IN_X_NAN);
        }

        if(ux == PINFBITPATT_DP64)
            return asdouble(PINFBITPATT_DP64);

        if(ux == NINFBITPATT_DP64)
            return 0.0;

        if(x >= EXP10_ARG_MAXF)
            return alm_exp_special(asdouble(PINFBITPATT_DP64), ALM_E_IN_X_INF);

        /* Flush to +0 only below log10(2^-1075); above this the kernel may
         * return the min subnormal (0x1). */
        if (x < EXP10_ARG_MINF)
            return alm_exp_special(0.0, ALM_E_IN_X_ZERO);

        /* |x| >= 307 but still finite: fall through to fast +HUGE kernel */
    }

    q = x * SIXTYFOUR_BY_LOG2_BASE10;
    q += ALM_EXP10_SHIFT;
    n = (int64_t)(asuint64(q) - EXP10_HUGE_BITS);
    dn = q - ALM_EXP10_SHIFT;

    r = _LIBM_POLY_FMA(dn, ALM_LOG2_BASE10_BY_64_TAIL,
           _LIBM_POLY_FMA(dn, ALM_LOG2_BASE10_BY_64_HEAD, x));

    j = n & (ALM_EXP10_TBL_SZ - 1);
    mexp = n >> EXP10_N;

    poly = POLY_EVAL_5_FMA(r, T10_C0, T10_C1, T10_C2, T10_C3, T10_C4);
    qv = r * poly;

    const struct exp10_tbl *tbl =
        &((const struct exp10_tbl *)ALM_EXP10_TBL_DATA)[j];
    th = tbl->head;
    tl = tbl->tail;

    /* fused edge gate: subnormal (mexp <= -1022) or top (mexp >= 1023) */
    if (unlikely((uint64_t)(mexp + 1021) >= 2044U)) {

        if (mexp <= -1022) { /* subnormal: scale by 2^(m+200) then 2^-200 */
            double s1 = asdouble((uint64_t)(mexp + EXPBIAS_DP64 + EXP10_DENORM_SPLIT)
                                 << EXPSHIFTBITS_DP64);
            const double s2 = 0x1p-200;
            double H = th * s1;
            double L = tl * s1;

            return (H + _LIBM_POLY_FMA(H, qv, L)) * s2;
        }

        { /* overflow: scale by 2^(m-200) then 2^+200 */
            double s1 = asdouble((uint64_t)(mexp - EXP10_DENORM_SPLIT + EXPBIAS_DP64)
                                 << EXPSHIFTBITS_DP64);
            const double s2 = 0x1p+200;
            double H = th * s1;
            double L = tl * s1;

            return (H + _LIBM_POLY_FMA(H, qv, L)) * s2;
        }
    }

    res = th + _LIBM_POLY_FMA(th, qv, tl);

    return asdouble(((uint64_t)(n - j) << (52 - EXP10_N)) + asuint64(res));
}
