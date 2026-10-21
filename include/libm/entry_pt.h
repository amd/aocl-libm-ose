/*
 * Copyright (C) 2018-2026, Advanced Micro Devices, Inc. All rights reserved.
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

#ifndef __AMD_LIBM_ENTRY_PT_PTR_H__
#define __AMD_LIBM_ENTRY_PT_PTR_H__

#define G_ENTRY_PT(fn) (*g_amd_libm_ep_##fn)

#define G_ENTRY_PT_ASM(fn) g_amd_libm_ep_##fn

#define G_ENTRY_PT_PTR(fn) g_amd_libm_ep_##fn

#ifndef alm_ep_func_t
typedef void (*alm_ep_func_t)(void);
#endif

/*
 * Generate g_amd_libm_ep_* declarations and initial kernels from this list.
 * The second column is the ALM_PROTO_* suffix.
 */
#define ALM_ENTRY_PTS(X) \
    X(acos,                   ARCH_AVX2) \
    X(acosh,                  ARCH_AVX2) \
    X(asin,                   ARCH_AVX2) \
    X(asinh,                  ARCH_AVX2) \
    X(atan2,                  ARCH_AVX2) \
    X(atan,                   ARCH_AVX2) \
    X(atanh,                  ARCH_AVX2) \
    X(cbrt,                   ARCH_AVX2) \
    X(ceil,                   ARCH_AVX2) \
    X(copysign,               ARCH_AVX2) \
    X(cos,                    ARCH_AVX2) \
    X(cosh,                   ARCH_AVX2) \
    X(cospi,                  REF) \
    X(exp10,                  ARCH_AVX2) \
    X(exp2,                   ARCH_AVX2) \
    X(exp,                    ARCH_AVX2) \
    X(expm1,                  ARCH_AVX2) \
    X(fabs,                   ARCH_AVX2) \
    X(fdim,                   OPT) \
    X(floor,                  ARCH_AVX2) \
    X(fma,                    FMA3) \
    X(fmax,                   ARCH_AVX2) \
    X(fmin,                   ARCH_AVX2) \
    X(fmod,                   ARCH_AVX2) \
    X(frexp,                  REF) \
    X(hypot,                  ARCH_AVX2) \
    X(ldexp,                  ARCH_AVX2) \
    X(log10,                  ARCH_AVX2) \
    X(log1p,                  ARCH_AVX2) \
    X(log2,                   ARCH_AVX2) \
    X(logb,                   ARCH_AVX2) \
    X(log,                    ARCH_AVX2) \
    X(modf,                   REF) \
    X(nan,                    REF) \
    X(nearbyint,              OPT) \
    X(nextafter,              REF) \
    X(nexttoward,             REF) \
    X(pow,                    ARCH_AVX2) \
    X(remainder,              ARCH_AVX2) \
    X(remquo,                 REF) \
    X(rint,                   REF) \
    X(round,                  ARCH_AVX2) \
    X(scalbln,                REF) \
    X(scalbn,                 REF) \
    X(sin,                    ARCH_AVX2) \
    X(sinh,                   ARCH_AVX2) \
    X(sinpi,                  REF) \
    X(sqrt,                   OPT) \
    X(tan,                    REF) \
    X(tanh,                   ARCH_AVX2) \
    X(tanpi,                  REF) \
    X(trunc,                  ARCH_AVX2) \
    X(erf,                    ARCH_AVX2) \
    X(erfinv,                 ARCH_AVX2) \
    X(erfc,                   ARCH_AVX2) \
    X(erfcinv,                ARCH_AVX2) \
    X(cdfnorm,                ARCH_AVX2) \
    X(cdfnorminv,             ARCH_AVX2) \
    /* Single Precision functions */ \
    X(acosf,                  ARCH_AVX2) \
    X(acoshf,                 ARCH_AVX2) \
    X(asinf,                  ARCH_AVX2) \
    X(asinhf,                 ARCH_AVX2) \
    X(atan2f,                 REF) \
    X(atanf,                  ARCH_AVX2) \
    X(atanhf,                 ARCH_AVX2) \
    X(cbrtf,                  ARCH_AVX2) \
    X(ceilf,                  ARCH_AVX2) \
    X(copysignf,              ARCH_AVX2) \
    X(cosf,                   ARCH_AVX2) \
    X(coshf,                  ARCH_AVX2) \
    X(cospif,                 REF) \
    X(exp10f,                 ARCH_AVX2) \
    X(exp2f,                  ARCH_AVX2) \
    X(expf,                   ARCH_AVX2) \
    X(expm1f,                 ARCH_AVX2) \
    X(fabsf,                  ARCH_AVX2) \
    X(fdimf,                  OPT) \
    X(floorf,                 ARCH_AVX2) \
    X(fmaf,                   FMA3) \
    X(fmaxf,                  ARCH_AVX2) \
    X(fminf,                  ARCH_AVX2) \
    X(fmodf,                  ARCH_AVX2) \
    X(frexpf,                 REF) \
    X(hypotf,                 ARCH_AVX2) \
    X(ldexpf,                 ARCH_AVX2) \
    X(log10f,                 ARCH_AVX2) \
    X(log1pf,                 ARCH_AVX2) \
    X(log2f,                  ARCH_AVX2) \
    X(logbf,                  ARCH_AVX2) \
    X(logf,                   ARCH_AVX2) \
    X(modff,                  REF) \
    X(nanf,                   REF) \
    X(nearbyintf,             OPT) \
    X(nextafterf,             REF) \
    X(nexttowardf,            REF) \
    X(powf,                   ARCH_AVX2) \
    X(remainderf,             ARCH_AVX2) \
    X(remquof,                REF) \
    X(rintf,                  REF) \
    X(roundf,                 ARCH_AVX2) \
    X(scalblnf,               REF) \
    X(scalbnf,                REF) \
    X(sinf,                   ARCH_AVX2) \
    X(sinhf,                  ARCH_AVX2) \
    X(sinpif,                 REF) \
    X(sqrtf,                  OPT) \
    X(tanf,                   ARCH_AVX2) \
    X(tanhf,                  ARCH_AVX2) \
    X(tanpif,                 REF) \
    X(truncf,                 ARCH_AVX2) \
    X(erff,                   ARCH_AVX2) \
    X(erfcf,                  ARCH_AVX2) \
    /* Complex variants */ \
    X(cexpf,                  ARCH_AVX2) \
    X(cexp,                   ARCH_AVX2) \
    X(clogf,                  ARCH_AVX2) \
    X(clog,                   ARCH_AVX2) \
    X(cpowf,                  ARCH_AVX2) \
    X(cpow,                   ARCH_AVX2) \
    /* Integer variants */ \
    X(finite,                 REF) \
    X(finitef,                REF) \
    X(ilogb,                  ARCH_AVX2) \
    X(ilogbf,                 ARCH_AVX2) \
    X(lrint,                  REF) \
    X(lrintf,                 REF) \
    X(lround,                 ARCH_AVX2) \
    X(lroundf,                ARCH_AVX2) \
    X(llrint,                 REF) \
    X(llrintf,                REF) \
    X(llround,                ARCH_AVX2) \
    X(llroundf,               ARCH_AVX2) \
    X(vrda_cbrt,              ARCH_AVX2) \
    X(vrda_cos,               ARCH_AVX2) \
    X(vrda_exp,               ARCH_AVX2) \
    X(vrda_exp2,              ARCH_AVX2) \
    X(vrda_exp10,             ARCH_AVX2) \
    X(vrda_expm1,             ARCH_AVX2) \
    X(vrda_log,               ARCH_AVX2) \
    X(vrda_log10,             ARCH_AVX2) \
    X(vrda_log1p,             ARCH_AVX2) \
    X(vrda_log2,              ARCH_AVX2) \
    X(vrda_sin,               ARCH_AVX2) \
    X(vrda_pow,               ARCH_AVX2) \
    X(vrda_fabs,              ARCH_AVX2) \
    X(vrda_sqrt,              ARCH_AVX2) \
    X(vrda_linearfrac,        ARCH_AVX2) \
    X(vrda_sincos,            ARCH_AVX2) \
    X(vrda_round,             ARCH_AVX2) \
    X(vrda_add,               ARCH_AVX2) \
    X(vrda_sub,               ARCH_AVX2) \
    X(vrda_mul,               ARCH_AVX2) \
    X(vrda_div,               ARCH_AVX2) \
    X(vrda_fmax,              ARCH_AVX2) \
    X(vrda_fmin,              ARCH_AVX2) \
    X(vrda_addi,              ARCH_AVX2) \
    X(vrda_subi,              ARCH_AVX2) \
    X(vrda_muli,              ARCH_AVX2) \
    X(vrda_divi,              ARCH_AVX2) \
    X(vrda_fmaxi,             ARCH_AVX2) \
    X(vrda_fmini,             ARCH_AVX2) \
    X(vrda_powx,              ARCH_AVX2) \
    X(vrsa_cosf,              ARCH_AVX2) \
    X(vrsa_expf,              ARCH_AVX2) \
    X(vrsa_exp2f,             ARCH_AVX2) \
    X(vrsa_exp10f,            ARCH_AVX2) \
    X(vrsa_expm1f,            ARCH_AVX2) \
    X(vrsa_log1pf,            ARCH_AVX2) \
    X(vrsa_sinf,              ARCH_AVX2) \
    X(vrsa_log2f,             ARCH_AVX2) \
    X(vrsa_cbrtf,             ARCH_AVX2) \
    X(vrsa_log10f,            ARCH_AVX2) \
    X(vrsa_logf,              ARCH_AVX2) \
    X(vrsa_powf,              ARCH_AVX2) \
    X(vrsa_fabsf,             ARCH_AVX2) \
    X(vrsa_sqrtf,             ARCH_AVX2) \
    X(vrsa_linearfracf,       ARCH_AVX2) \
    X(vrsa_sincosf,           ARCH_AVX2) \
    X(vrsa_roundf,            ARCH_AVX2) \
    X(vrsa_addf,              ARCH_AVX2) \
    X(vrsa_subf,              ARCH_AVX2) \
    X(vrsa_mulf,              ARCH_AVX2) \
    X(vrsa_divf,              ARCH_AVX2) \
    X(vrsa_fmaxf,             ARCH_AVX2) \
    X(vrsa_fminf,             ARCH_AVX2) \
    X(vrsa_addfi,             ARCH_AVX2) \
    X(vrsa_subfi,             ARCH_AVX2) \
    X(vrsa_mulfi,             ARCH_AVX2) \
    X(vrsa_divfi,             ARCH_AVX2) \
    X(vrsa_fmaxfi,            ARCH_AVX2) \
    X(vrsa_fminfi,            ARCH_AVX2) \
    X(vrsa_powxf,             ARCH_AVX2) \
    X(vrsa_acosf,             ARCH_AVX2) \
    X(vrsa_asinf,             ARCH_AVX2) \
    X(vrsa_atanf,             ARCH_AVX2) \
    X(vrsa_coshf,             ARCH_AVX2) \
    X(vrsa_erff,              ARCH_AVX2) \
    X(vrsa_tanhf,             ARCH_AVX2) \
    X(vrsa_tanf,              ARCH_AVX2) \
    X(vrda_atan,              ARCH_AVX2) \
    X(vrda_erf,               ARCH_AVX2) \
    X(vrda_tan,               ARCH_AVX2) \
    X(vrda_tanh,              ARCH_AVX2) \
    X(vrda_cosh,              ARCH_AVX2) \
    X(vrda_erfc,              ARCH_AVX2) \
    X(vrda_erfinv,            ARCH_AVX2) \
    X(vrsa_erfcf,             ARCH_AVX2) \
    X(vrda_cdfnorm,           ARCH_AVX2) \
    X(vrda_cdfnorminv,        ARCH_AVX2) \
    X(vrda_erfcinv,           ARCH_AVX2) \
    X(sincos,                 ARCH_AVX2) \
    X(sincosf,                ARCH_AVX2) \
    X(vrs4_acosf,             ARCH_AVX2) \
    X(vrs4_cosf,              ARCH_AVX2) \
    X(vrs4_cbrtf,             FMA3) \
    X(vrs4_expf,              ARCH_AVX2) \
    X(vrs4_exp2f,             ARCH_AVX2) \
    X(vrs4_exp10f,            ARCH_AVX2) \
    X(vrs4_expm1f,            FMA3) \
    X(vrs4_logf,              ARCH_AVX2) \
    X(vrs4_log2f,             ARCH_AVX2) \
    X(vrs4_log10f,            ARCH_AVX2) \
    X(vrs4_log1pf,            FMA3) \
    X(vrs4_sinf,              ARCH_AVX2) \
    X(vrs4_tanf,              ARCH_AVX2) \
    X(vrs4_coshf,             ARCH_AVX2) \
    X(vrs4_tanhf,             ARCH_AVX2) \
    X(vrs4_powf,              ARCH_AVX2) \
    X(vrs4_powxf,             ARCH_AVX2) \
    X(vrs4_asinf,             ARCH_AVX2) \
    X(vrs4_atanf,             ARCH_AVX2) \
    X(vrs4_erff,              ARCH_AVX2) \
    X(vrs4_fabsf,             ARCH_AVX2) \
    X(vrs4_sqrtf,             ARCH_AVX2) \
    X(vrs4_linearfracf,       ARCH_AVX2) \
    X(vrs4_sincosf,           ARCH_AVX2) \
    X(vrs4_erfcf,             ARCH_AVX2) \
    X(vrs4_roundf,            ARCH_AVX2) \
    X(vrs8_logf,              ARCH_AVX2) \
    X(vrs8_log10f,            ARCH_AVX2) \
    X(vrs8_cbrtf,             ARCH_AVX2) \
    X(vrs8_expf,              ARCH_AVX2) \
    X(vrs8_exp2f,             ARCH_AVX2) \
    X(vrs8_exp10f,            ARCH_AVX2) \
    X(vrs8_sinf,              ARCH_AVX2) \
    X(vrs8_tanf,              ARCH_AVX2) \
    X(vrs8_atanf,             ARCH_AVX2) \
    X(vrs8_cosf,              ARCH_AVX2) \
    X(vrs8_acosf,             ARCH_AVX2) \
    X(vrs8_coshf,             ARCH_AVX2) \
    X(vrs8_tanhf,             ARCH_AVX2) \
    X(vrs8_powf,              ARCH_AVX2) \
    X(vrs8_powxf,             ARCH_AVX2) \
    X(vrs8_log2f,             ARCH_AVX2) \
    X(vrs8_asinf,             ARCH_AVX2) \
    X(vrs8_erff,              ARCH_AVX2) \
    X(vrs8_fabsf,             ARCH_AVX2) \
    X(vrs8_sqrtf,             ARCH_AVX2) \
    X(vrs8_linearfracf,       ARCH_AVX2) \
    X(vrs8_sincosf,           ARCH_AVX2) \
    X(vrs8_erfcf,             ARCH_AVX2) \
    X(vrs8_roundf,            ARCH_AVX2) \
    X(vrs16_logf,             ARCH_ZN4) \
    X(vrs16_expf,             ARCH_ZN4) \
    X(vrs16_erff,             ARCH_ZN4) \
    X(vrs16_sinf,             ARCH_ZN4) \
    X(vrs16_asinf,            ARCH_ZN4) \
    X(vrs16_exp10f,           ARCH_ZN4) \
    X(vrs16_exp2f,            ARCH_ZN4) \
    X(vrs16_tanf,             ARCH_ZN4) \
    X(vrs16_atanf,            ARCH_ZN4) \
    X(vrs16_cosf,             ARCH_ZN4) \
    X(vrs16_acosf,            ARCH_ZN4) \
    X(vrs16_tanhf,            ARCH_ZN4) \
    X(vrs16_coshf,            ARCH_ZN4) \
    X(vrs16_powf,             ARCH_ZN4) \
    X(vrs16_powxf,            ARCH_ZN4) \
    X(vrs16_log2f,            ARCH_ZN4) \
    X(vrs16_log10f,           ARCH_ZN4) \
    X(vrs16_sqrtf,            ARCH_ZN4) \
    X(vrs16_fabsf,            ARCH_ZN4) \
    X(vrs16_linearfracf,      ARCH_ZN4) \
    X(vrs16_sincosf,          ARCH_ZN4) \
    X(vrs16_erfcf,            ARCH_ZN4) \
    X(vrs16_roundf,           ARCH_ZN4) \
    X(vrd2_cbrt,              FMA3) \
    X(vrd2_cos,               ARCH_AVX2) \
    X(vrd2_cosh,              ARCH_AVX2) \
    X(vrd2_exp,               ARCH_AVX2) \
    X(vrd2_exp2,              ARCH_AVX2) \
    X(vrd2_exp10,             ARCH_AVX2) \
    X(vrd2_log,               ARCH_AVX2) \
    X(vrd2_log2,              ARCH_AVX2) \
    X(vrd2_log10,             FMA3) \
    X(vrd2_log1p,             FMA3) \
    X(vrd2_pow,               ARCH_AVX2) \
    X(vrd2_powx,              ARCH_AVX2) \
    X(vrd2_sin,               ARCH_AVX2) \
    X(vrd2_tan,               ARCH_AVX2) \
    X(vrd2_tanh,              ARCH_AVX2) \
    X(vrd2_atan,              ARCH_AVX2) \
    X(vrd2_atan2,             ARCH_AVX2) \
    X(vrd2_erf,               ARCH_AVX2) \
    X(vrd2_erfinv,            ARCH_AVX2) \
    X(vrd2_sincos,            ARCH_AVX2) \
    X(vrd2_sqrt,              ARCH_AVX2) \
    X(vrd2_fabs,              ARCH_AVX2) \
    X(vrd2_linearfrac,        ARCH_AVX2) \
    X(vrd2_erfc,              ARCH_AVX2) \
    X(vrd2_round,             ARCH_AVX2) \
    X(vrd2_cdfnorm,           ARCH_AVX2) \
    X(vrd2_cdfnorminv,        ARCH_AVX2) \
    X(vrd2_erfcinv,           ARCH_AVX2) \
    X(vrd4_cos,               ARCH_AVX2) \
    X(vrd4_exp,               ARCH_AVX2) \
    X(vrd4_exp2,              ARCH_AVX2) \
    X(vrd4_exp10,             ARCH_AVX2) \
    X(vrd4_log,               ARCH_AVX2) \
    X(vrd4_log2,              ARCH_AVX2) \
    X(vrd4_pow,               ARCH_AVX2) \
    X(vrd4_powx,              ARCH_AVX2) \
    X(vrd4_sin,               ARCH_AVX2) \
    X(vrd4_tan,               ARCH_AVX2) \
    X(vrd4_tanh,              ARCH_AVX2) \
    X(vrd4_atan,              ARCH_AVX2) \
    X(vrd4_atan2,             ARCH_AVX2) \
    X(vrd4_erf,               ARCH_AVX2) \
    X(vrd4_erfinv,            ARCH_AVX2) \
    X(vrd4_sincos,            ARCH_AVX2) \
    X(vrd4_sqrt,              ARCH_AVX2) \
    X(vrd4_fabs,              ARCH_AVX2) \
    X(vrd4_linearfrac,        ARCH_AVX2) \
    X(vrd4_erfc,              ARCH_AVX2) \
    X(vrd4_round,             ARCH_AVX2) \
    X(vrd4_cdfnorm,           ARCH_AVX2) \
    X(vrd4_cdfnorminv,        ARCH_AVX2) \
    X(vrd4_erfcinv,           ARCH_AVX2) \
    X(vrd8_cos,               ARCH_ZN4) \
    X(vrd8_exp,               ARCH_ZN4) \
    X(vrd8_exp2,              ARCH_ZN4) \
    X(vrd8_exp10,             ARCH_ZN4) \
    X(vrd8_log,               ARCH_ZN4) \
    X(vrd8_log2,              ARCH_ZN4) \
    X(vrd8_pow,               ARCH_ZN4) \
    X(vrd8_powx,              ARCH_ZN4) \
    X(vrd8_sin,               ARCH_ZN4) \
    X(vrd8_asin,              ARCH_ZN4) \
    X(vrd8_acos,              ARCH_ZN4) \
    X(vrd8_tan,               ARCH_ZN4) \
    X(vrd8_tanh,              ARCH_ZN4) \
    X(vrd8_cosh,              ARCH_ZN4) \
    X(vrd8_atan,              ARCH_ZN4) \
    X(vrd8_atan2,             ARCH_ZN4) \
    X(vrd8_erf,               ARCH_ZN4) \
    X(vrd8_sincos,            ARCH_ZN4) \
    X(vrd8_linearfrac,        ARCH_ZN4) \
    X(vrd8_sqrt,              ARCH_ZN4) \
    X(vrd8_fabs,              ARCH_ZN4) \
    X(vrd8_erfc,              ARCH_ZN4) \
    X(vrd8_erfinv,            ARCH_ZN4) \
    X(vrd8_round,             ARCH_ZN4) \
    X(vrd8_cdfnorm,           ARCH_ZN4) \
    X(vrd8_cdfnorminv,        ARCH_ZN4) \
    X(vrd8_erfcinv,           ARCH_ZN4) \
    X(vrd2_acos,              ARCH_AVX2) \
    X(vrd4_acos,              ARCH_AVX2) \
    X(vrda_acos,              ARCH_AVX2) \
    X(vrd4_cosh,              ARCH_AVX2) \
    X(vrd2_asin,              ARCH_AVX2) \
    X(vrd4_asin,              ARCH_AVX2) \
    X(vrda_asin,              ARCH_AVX2) \
    /* Stable Sort (Keep this section isolated from other libm content) */ \
    X(stablesort_getsize_64f, ARCH_AVX2) \
    X(stablesort_ascend_64f,  ARCH_AVX2)

#define ALM_EP_EXTERN(NAME, KIND) extern alm_ep_func_t G_ENTRY_PT_PTR(NAME);
ALM_ENTRY_PTS(ALM_EP_EXTERN)
#undef ALM_EP_EXTERN

#endif	/* __AMD_LIBM_ENTRY_PT_PTR_H__ */
