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
 * Contains implementation of powf()
 * Prototype :
 * float powf(float x, float y)
 *
 * Algorithm
 * x^y = 2^(y*log2(x))
 *
 * log2(x): 128-entry table, r = m*(1/G)-1, log2x = (E + log2 G) + r*P(r).
 *          y is fused in so log2(x) is never rounded: ylogx = fma(y, r*P(r), y*(E+log2 G)).
 * 2^t    : 128-entry table; round t to n/128, result = tbl[j] + (n<<ESHIFT), 2^r-1 = deg-2 poly.
 * Near 1 : table-free w*P(w^2), w = (x-1)/(x+1).
 * Special cases, sign and subnormal handling per C/IEEE powf.
 * (IEEE bit-pattern constants are from libm_util_amd.h.)
 */

#include "libm_macros.h"
#include "libm_util_amd.h"
#include <libm/alm_special.h>
#include <libm/typehelper.h>
#include <libm/amd_funcs_internal.h>
#include <libm/compiler.h>
#include <libm/poly.h>

#include "logexpf_data.h"

/* alm_powf_special() error code (see src/alm_special.c): pow(±0, y<0) pole */
#define POW_X_ZERO_Z_INF   2

/* ---- constants ---- */
#define EXPF_HUGE45 0x1.8000000000000p+45        /* 1.5*2^45: add-shifter to round to the 1/128 grid */
#define T_MAX  128.0                             /* 2^t overflow gate  (t = y*log2 x) */
#define T_MIN  (-150.0)                          /* 2^t underflow gate */
#define POWF_NEAR1_LO 0x3F760000U                /* near-1 band: x in [0.9609375, */
#define POWF_NEAR1_HI 0x3F850000U                /*                    1.0390625] */

/* ---- special-case predicates ---- */
/* Classify exponent y's integer parity: 0 = not an integer, 1 = odd, 2 = even. */
static inline int checkint(uint32_t iy){
    int32_t e = iy >> EXPSHIFTBITS_SP32 & 0xff;
    if (e < EMAX_SP32) return 0;                                  /* |y| < 1 -> non-integer */
    if (e > EMAX_SP32 + EXPSHIFTBITS_SP32) return 2;              /* |y| huge -> even integer */
    if (iy & (uint32_t)((1 << (EMAX_SP32 + EXPSHIFTBITS_SP32 - e)) - 1)) return 0;
    if (iy & (uint32_t)(1 << (EMAX_SP32 + EXPSHIFTBITS_SP32 - e))) return 1;
    return 2;
}
/* True if x is a signaling NaN (quiet bit clear) -> must raise FE_INVALID. */
static inline int isSignalingNaN(float x){
    uint32_t ix = asuint32(x);
    return 2 * (ix ^ QNAN_MASK_32) > 2u * QNANBITPATT_SP32;
}
/* Top 12 bits (sign+exponent) of a double, used to fast-gate the 2^t range. */
static inline uint64_t top12(double x){ return asuint64(x) >> (64 - 12); }
/* True if ix is +/-0, +/-inf, or NaN -> the values needing special handling. */
static inline int zeroinfnan(uint32_t ix){ return 2 * ix - 1 >= 2u * PINFBITPATT_SP32 - 1; }

/* 2^t, with the powf result sign carried in sign_bias. */
static inline float calculate_exp2(double t, uint64_t sign_bias){
    if (unlikely ((top12(t) & 0x7ff) > top12(T_MAX))) {
        if (t > T_MAX)
            return alm_expf_special(asfloat(((uint32_t)(sign_bias >> 32) | PINFBITPATT_SP32)), ALM_E_IN_X_INF);
        if (t < T_MIN)
            return alm_expf_special(asfloat((uint32_t)(sign_bias >> 32)), ALM_E_IN_X_ZERO);
    }
    double dn = t + EXPF_HUGE45;                            /* round t to nearest n/128 */
    uint64_t n = asuint64(dn);
    dn -= EXPF_HUGE45;                                      /* dn = n/128 */
    double r  = t - dn;                                     /* r = t - n/128 */
    uint64_t jl = n & (ALM_EXPF_M - 1);
    double tbl = asdouble(sign_bias | (__expf_core_128[jl] + (n << ALM_EXPF_ESHIFT)));
    double poly = ALM_EXPF_POLY(r);                         /* 2^r - 1 */
    return (float)(tbl + tbl * poly);
}

/* ============================================================
 * powf(x,y) = 2^(y*log2 x).
 * ============================================================ */
float
ALM_PROTO_OPT(powf)(float x, float y)
{
    double logx, ylogx, r;
    uint32_t ux = asuint32(x), uy = asuint32(y);
    uint64_t sign_bias = 0;

    if (unlikely (((ux - POS_LNORMAL_F32) >= (PINFBITPATT_SP32 - POS_LNORMAL_F32)) || zeroinfnan (uy))) {
        if (unlikely (zeroinfnan (uy))) {
            if (2 * uy == 0) return isSignalingNaN (x) ? x + y : 1.0f;      /* pow(x,0)=1 */
            if (ux == POS_ONE_F32) return isSignalingNaN (y) ? x + y : 1.0f;/* pow(1,y)=1 */
            if (2 * ux > 2u * PINFBITPATT_SP32 || 2 * uy > 2u * PINFBITPATT_SP32) return x + y; /* nan */
            if (2 * ux == 2 * POS_ONE_F32) return 1.0f;                     /* pow(|x|=1, inf/nan)=1 */
            if ((2 * ux < 2 * POS_ONE_F32) == !(uy & SIGNBIT_SP32)) return 0.0f;
            return y * y;
        }
        if (unlikely (zeroinfnan (ux))) {
            float x2 = x * x;
            if (ux & SIGNBIT_SP32 && checkint (uy) == 1) { x2 = -x2; sign_bias = SIGNBIT_DP64; }
            if (2 * ux == 0 && uy & SIGNBIT_SP32) {     /* pow(±0, y<0): pole, raise FE_DIVBYZERO */
                float z = asfloat((uint32_t)(sign_bias >> 32) | PINFBITPATT_SP32);
                return alm_powf_special(z, POW_X_ZERO_Z_INF); }
            return uy & SIGNBIT_SP32 ? (1 / x2) : x2;
        }
        if (ux & SIGNBIT_SP32) {
            int yint = checkint (uy);
            if (yint == 0) return (float)sqrt(x);                           /* neg^non-int -> NaN (+FE_INVALID) */
            if (yint == 1) sign_bias = SIGNBIT_DP64;                        /* neg^odd -> negative */
            ux &= ~SIGNBIT_SP32;                                           /* work with |x| */
            x = asfloat(ux);
        }
        if (ux < POS_LNORMAL_F32) {                                        /* subnormal x: normalize */
            ux = asuint32(x * (float)(1U << EXPSHIFTBITS_SP32));
            ux &= ~SIGNBIT_SP32;
            ux -= EXPSHIFTBITS_SP32 << EXPSHIFTBITS_SP32;
            x = asfloat(ux);
        }
    }

    /* near-1: table-free, w = (x-1)/(x+1) */
    if ((POWF_NEAR1_HI - ux) < (POWF_NEAR1_HI - POWF_NEAR1_LO)) {
        double dx = (double)x;
        r  = dx - 1.0;
        double w  = r / (2.0 + r);
        double w2 = w * w;
        logx  = w * ALM_LOGF_COLD(w2);
        ylogx = (double)y * logx;
        return calculate_exp2(ylogx, sign_bias);
    }

    /* general: 128-entry log2 table; y folded into the reconstruction below */
    int32_t  E  = ((int32_t)ux >> EXPSHIFTBITS_SP32) - EMAX_SP32;  /* arithmetic shift tolerates the
                                                                   * sign-set ux from subnormal-x
                                                                   * normalization */
    uint32_t mb = ux & MANTBITS_SP32;
    uint32_t j  = mb >> (EXPSHIFTBITS_SP32 - ALM_LOGF_N128);
    double   m  = (double)asfloat(mb | ONEEXPBITS_SP32);
    double   r0 = _LIBM_POLY_FMA(m, __logf_core_128[j].rinv, -1.0);
    double inner = ALM_LOGF_INNER_128(r0);
    double A     = (double)E + __logf_core_128[j].lg;   /* log2x = A + r0*inner */
    ylogx = _LIBM_POLY_FMA((double)y, r0 * inner, (double)y * A);  /* = y*log2x, unrounded */
    return calculate_exp2(ylogx, sign_bias);
}
