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
 * Shared base-2 log/exp lookup tables, reduction constants and residual
 * polynomials used by powf().
 *
 *   __logf_core_N[j]   = { 1/G_j, log2(G_j) }, G_j the midpoint of mantissa bin j.
 *   __expf_core_128[j] = pre-biased bits of 2^(j/128): bits(2^(j/128)) - (j<<ESHIFT).
 */
#ifndef ALM_LOGEXPF_DATA_H
#define ALM_LOGEXPF_DATA_H

struct alm_logf_row {
    double rinv;   /* 1/G_j     */
    double lg;     /* log2(G_j) */
};

extern const struct alm_logf_row __logf_core_128[128];  /* 128-entry log2 core   */
extern const uint64_t            __expf_core_128[128];  /* pre-biased 2^(j/128)  */

/* index / reconstruction parameters */
#define ALM_LOGF_N128    7
#define ALM_EXPF_M       128
#define ALM_EXPF_ESHIFT  45                        /* 52 - log2(M): exponent injection */

/* base-2 residual polynomials */
#define ALM_LOGF_INNER_128(r) ((0x1.71547652b0649p0 + (r)*(-0x1.71550941fa1fap-1 + (r)*0x1.ec71c3a24b08bp-2)))
/* near-1: log2(x) = w*COLD(w^2), w = (x-1)/(x+1) */
#define ALM_LOGF_COLD(w2)     (((0x1.71547652b8323p1 + (w2)*0x1.ec709dac4b702p-1) + ((w2)*(w2))*0x1.277f8a0ea2a39p-1))

/* 2^r - 1 = r * EXP_INNER(r) */
#define ALM_EXPF_INNER(r)      ((0x1.62e43f02ae039p-1 + (r)*0x1.ebfbdff82c00fp-3))
#define ALM_EXPF_POLY(r)       ((r) * ALM_EXPF_INNER(r))

#endif /* ALM_LOGEXPF_DATA_H */
