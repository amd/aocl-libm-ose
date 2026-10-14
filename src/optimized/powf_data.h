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

#ifndef POWF_DATA_H
#define POWF_DATA_H

/* Float-domain bit patterns / thresholds */
#define POWF_SINGLE_PRECISION_BIAS     127                 /* IEEE754 binary32 exponent bias */
#define POWF_SINGLE_PRECISION_MANTISSA 0x007FFFFFu         /* 23-bit mantissa mask */
#define POWF_ONE_BY_TWO                0x3f000000u         /* 0.5f bits */
#define POWF_MANT_MASK_N               0x007F8000u         /* top 8 mantissa bits (256-entry table index) */
#define POWF_F32_MIN_NORMAL            0x00800000u         /* smallest normal float bits */
#define POWF_F32_POS_INF               0x7f800000u         /* +Inf float bits */

/* Double-domain thresholds used by the exp path */
#define POWF_LOG_LN2                   0x1.62e42fefa39efp-1   /* ln(2) */
#define POWF_LN2BY_TBLSZ               0x1.62e42fefa39efp-7   /* ln(2)/64 */
#define POWF_TBLSZ_BYLN2               0x1.71547652b82fep+0   /* 1/ln(2) */
#define POWF_EXP_HUGE                  0x1.8000000000000p+52  /* 2^52*(1+1/2); magic for int rounding via float add */
/* Use U (not ULL): on LP64, uint64_t is unsigned long and _MM512_SET1_U64x8
 * is _Generic on uint64_t — ULL would fail to match. */
#define POWF_EXPF_MAX_U64              0x4056000000000000U    /* 88.0 as f64 bits */
#define POWF_F64_ABS_MASK              0x7fffffffffffffffU    /* clear f64 sign bit */

/* log(1+f) coefficients of r^2, r^3, ... */
#define POWF_LOG_C2                    0x1.0000000000000p-1    /* 1/2 */
#define POWF_LOG_C3                    0x1.5555555555555p-2    /* 1/3 */
#define POWF_LOG_C4                    0x1.0000000000000p-2    /* 1/4 */
#define POWF_LOG_C5                    0x1.999999999999ap-3    /* 1/5 */
#define POWF_LOG_C6                    0x1.5555555555555p-3    /* 1/6 */
#define POWF_LOG_C7                    0x1.2492492492492p-3    /* 1/7 */
#define POWF_LOG_C8                    0x1.0000000000000p-3    /* 1/8 */
#define POWF_LOG_C9                    0x1.c71c71c71c71cp-4    /* 1/9 */

/* exp(r) polynomial D1..D6 */
#define POWF_EXP_D1                    0x1.0000014439a91p0     /* exp(r) poly D1 */
#define POWF_EXP_D2                    0x1.62e43170e3344p-1    /* exp(r) poly D2 */
#define POWF_EXP_D3                    0x1.ebf906bc4c115p-3    /* exp(r) poly D3 */
#define POWF_EXP_D4                    0x1.c6ae2bb88c0c8p-5    /* exp(r) poly D4 */
#define POWF_EXP_D5                    0x1.3d1079db4ef69p-7    /* exp(r) poly D5 */
#define POWF_EXP_D6                    0x1.5f8905cb0cc4ep-10   /* exp(r) poly D6 */

#endif /* POWF_DATA_H */
