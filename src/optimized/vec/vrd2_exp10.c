/*
 * Copyright (C) 2026, Advanced Micro Devices, Inc. All rights reserved.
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
 */

/*
 * Signature:
 *   v_f64x2_t amd_vrd2_exp10(v_f64x2_t x)   [AVX2, 2 doubles]
 *
 * ---------------------------------------------------------------------------
 * Math (what we compute)
 * ---------------------------------------------------------------------------
 *   10^x = 2^(x * log2(10)) = 2^n * 2^f,   n = round(x * log2(10)),
 *                                            f = x*log2(10) - n,  |f| <= 1/2
 *
 * Fast path (see vrd2_exp10_fastpath below):
 *   1. Split x*log2(10) into integer n and small fraction f (|f| <= 1/2).
 *   2. Approximate 2^f with a degree-11 minimax poly in f; evaluates the
 *      leading (C0 + C1*f) fused and the remainder f^2*Q(f) via Estrin.
 *   3. Fold 2^n into the polynomial result's biased exponent (n << 52).
 *
 * ---------------------------------------------------------------------------
 * Control flow
 * ---------------------------------------------------------------------------
 *   1. Mark lanes with x < -307, x >= ~308.25, NaN, or +/-Inf for scalar exp10.
 *   2. Run the vector fast path on all lanes.
 *   3. If any lane was marked, replace only those lanes with scalar exp10.
 */

#include <immintrin.h>

#include <libm_util_amd.h>
#include <libm_macros.h>
#include <libm/types.h>
#include <libm/typehelper.h>
#include <libm/typehelper-vec.h>
#include <libm/amd_funcs_internal.h>
#include <libm/compiler.h>

#define AMD_LIBM_FMA_USABLE 1
#include <libm/poly-vec.h>

static const struct {
    v_f64x2_t neg_arg_max;    /* 307.0: scalar when x < -neg_arg_max */
    v_f64x2_t pos_arg_max;    /* ~308.25: scalar when x >= pos_arg_max */
    v_f64x2_t log2_10_hi;
    v_f64x2_t log2_10_lo;
    v_f64x2_t huge;
    v_f64x2_t poly[12];       /* 2^f minimax coeffs C0..C11, degree-11 in f */
} v2_exp10_data = {
    /*
     * Vector fast-path domain: -neg_arg_max <= x < pos_arg_max.
     * neg_arg_max stays at 307.  pos_arg_max is the log10(DBL_MAX) band.
     */
    .neg_arg_max = _MM_SET1_PD2(0x1.33p+8),              /* 307.0 */
    .pos_arg_max = _MM_SET1_PD2(0x1.34413509f79ffp+8),   /* ~308.25 */
    .log2_10_hi = _MM_SET1_PD2(0x1.a934f0979a370p+1),  /* 3.321928095  */
    .log2_10_lo = _MM_SET1_PD2(0x1.5fc9257edfe9bp-51), /* 6.10251e-16  */
    .huge       = _MM_SET1_PD2(0x1.8p+52),
    /* Degree-11 minimax coeffs for 2^f, |f| <= 1/2. */
    .poly = {
        _MM_SET1_PD2(0x1p0),                /* C0:  1.0           */
        _MM_SET1_PD2(0x1.62e42fefa39efp-1), /* C1:  0.693147181  */
        _MM_SET1_PD2(0x1.ebfbdff82c5adp-3), /* C2:  0.240226507  */
        _MM_SET1_PD2(0x1.c6b08d7049fd1p-5), /* C3:  0.055504109  */
        _MM_SET1_PD2(0x1.3b2ab6fb9f413p-7), /* C4:  0.009618129  */
        _MM_SET1_PD2(0x1.5d87fe78cf26ep-10),/* C5:  0.001333356  */
        _MM_SET1_PD2(0x1.43091310bf6c4p-13),/* C6:  0.000154035  */
        _MM_SET1_PD2(0x1.ffcbfba7b847p-17), /* C7:  1.525273e-05  */
        _MM_SET1_PD2(0x1.62bfc3c1c57ddp-20),/* C8:  1.321543e-06  */
        _MM_SET1_PD2(0x1.b526788bf2853p-24),/* C9:  1.017820e-07  */
        _MM_SET1_PD2(0x1.e620fb7baec71p-28),/* C10: 7.074106e-09  */
        _MM_SET1_PD2(0x1.e7aa0e43a8875p-32),/* C11: 4.435281e-10  */
    },
};

#define V2_EXP10_NEG_ARG_MAX  v2_exp10_data.neg_arg_max
#define V2_EXP10_POS_ARG_MAX  v2_exp10_data.pos_arg_max
#define V2_EXP10_LOG2_10_HI   v2_exp10_data.log2_10_hi
#define V2_EXP10_LOG2_10_LO   v2_exp10_data.log2_10_lo
#define V2_EXP10_HUGE         v2_exp10_data.huge
#define V2_EXP10_C0           v2_exp10_data.poly[0]
#define V2_EXP10_C1           v2_exp10_data.poly[1]
#define V2_EXP10_C2           v2_exp10_data.poly[2]
#define V2_EXP10_C3           v2_exp10_data.poly[3]
#define V2_EXP10_C4           v2_exp10_data.poly[4]
#define V2_EXP10_C5           v2_exp10_data.poly[5]
#define V2_EXP10_C6           v2_exp10_data.poly[6]
#define V2_EXP10_C7           v2_exp10_data.poly[7]
#define V2_EXP10_C8           v2_exp10_data.poly[8]
#define V2_EXP10_C9           v2_exp10_data.poly[9]
#define V2_EXP10_C10          v2_exp10_data.poly[10]
#define V2_EXP10_C11          v2_exp10_data.poly[11]

/*
 * Lanes needing scalar exp10: x < -neg_arg_max and x >= pos_arg_max, which cover
 * exp10(x) going to subnormal, underflow, overflow, NaN, and +/-Inf.
 */
static inline ALM_ALWAYS_INLINE v_u64x2_t
vrd2_exp10_scalar_mask(v_f64x2_t x)
{
    return as_v2_u64_f64(_mm_cmp_pd((__m128d)x, (__m128d)(-V2_EXP10_NEG_ARG_MAX), _CMP_LT_OQ))
         | as_v2_u64_f64(_mm_cmp_pd((__m128d)x, (__m128d)V2_EXP10_POS_ARG_MAX, _CMP_NLT_UQ));
}

/*
 * Branch-free fast path, no domain checks.  Best accuracy when
 * -neg_arg_max <= x <= neg_arg_max; still used for neg_arg_max < x < pos_arg_max
 * (large normals).  Caller routes x < -neg_arg_max, x >= pos_arg_max, NaN,
 * and +/-Inf to scalar.
 *
 * Identity:
 *   10^x = 2^(x*log2(10)) = 2^n * 2^f
 * where n = round(x*log2(10)) is an integer and f = x*log2(10) - n, |f| <= 1/2.
 * n is applied by the biased exponent of the polynomial result; 2^f is handled
 * by a degree-11 minimax polynomial in f.
 */
static inline ALM_ALWAYS_INLINE v_f64x2_t
vrd2_exp10_fastpath(v_f64x2_t x)
{
    /*
     * Step 1: base-2 exponent estimate x*log2(10), split into HI and LO parts
     * for accuracy.  phi uses the HI half; e recovers the rounding error of
     * phi, and tail = x*LO + e holds the low-order bits dropped from phi.
     */
    v_f64x2_t phi  = x * V2_EXP10_LOG2_10_HI;
    v_f64x2_t e    = mul_add(x, V2_EXP10_LOG2_10_HI, -phi);  /* rounding error of phi */
    v_f64x2_t tail = mul_add(x, V2_EXP10_LOG2_10_LO, e);     /* x*lo + error */

    /*
     * Step 2: round to integer n = nearest(x*log2(10)) via (s + HUGE) - HUGE.
     * Use the full value s = phi+tail, not phi alone, or n can be wrong by 1
     * near half-integers.  n becomes the 2^n exponent.
     */
    v_f64x2_t s  = phi + tail;
    v_f64x2_t t  = s + V2_EXP10_HUGE;
    v_u64x2_t n  = as_v2_u64_f64(t);
    v_f64x2_t dn = t - V2_EXP10_HUGE;   /* n as a double */

    /*
     * Step 3: f = x*log2(10) - n,  |f| <= 1/2.
     * Compute as (phi-dn)+tail to avoid losing the tail in cancellation.
     */
    v_f64x2_t f = (phi - dn) + tail;

    /*
     * Step 4: approximate 2^f with a degree-11 minimax polynomial in f.
     *
     *   2^f = (C0 + C1*f) + f^2 * (C2 + C3*f + ... + C11*f^9)
     *
     * The dominant (C0 + C1*f) is kept as one fused op for accuracy; the small
     * remainder Q(f) uses Estrin (POLY_EVAL_9) for a short FMA chain (fast).
     */
    v_f64x2_t f2   = f * f;
    v_f64x2_t lead = mul_add(V2_EXP10_C1, f, V2_EXP10_C0);   /* C0 + C1*f */
    v_f64x2_t corr = POLY_EVAL_9(f,
            V2_EXP10_C2, V2_EXP10_C3, V2_EXP10_C4, V2_EXP10_C5,
            V2_EXP10_C6, V2_EXP10_C7, V2_EXP10_C8, V2_EXP10_C9,
            V2_EXP10_C10, V2_EXP10_C11);
    v_f64x2_t poly = mul_add(f2, corr, lead);

    /*
     * Step 5: result = poly * 2^n.
     */
    return as_v2_f64_u64(as_v2_u64_f64(poly) + (n << 52));
}

#define SCALAR_EXP10 ALM_PROTO_OPT(exp10)

static inline ALM_ALWAYS_INLINE v_f64x2_t
exp10_specialcase(v_f64x2_t x, v_f64x2_t result, v_u64x2_t cond)
{
    return call_v2_f64(SCALAR_EXP10, x, result, cond);
}

/*
 * amd_vrd2_exp10 (__m128d): AVX2, two IEEE-754 doubles per register.
 * Runs vrd2_exp10_fastpath on all lanes; lanes outside the finite primary
 * range (see V2_EXP10_NEG_ARG_MAX / V2_EXP10_POS_ARG_MAX) are fixed up via scalar exp10.
 */
v_f64x2_t
ALM_PROTO_OPT(vrd2_exp10)(v_f64x2_t x)
{
    v_u64x2_t need_scalar = vrd2_exp10_scalar_mask(x);
    int any_need_scalar = any_v2_u64_loop(need_scalar);

    /* Fast path: 10^x = 2^(x * log2(10)) */
    v_f64x2_t result = vrd2_exp10_fastpath(x);

    if (unlikely(any_need_scalar)) {
        return exp10_specialcase(x, result, need_scalar);
    }

    return result;
}
