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

#include <fn_macros.h>
#include <libm/types.h>
#include <libm/entry_pt.h>
#include "entry_pt_macros.h"

/*
 * Generate the trampolines and their public weak aliases from this list.
 * Each name is mapped as amd_<name>, and <name> is a weak alias of it.
 */
#define ALM_FN_MAPS(X) \
    /* Scalar Arithmetic Functions */ \
    X(copysign) \
    X(copysignf) \
    X(finite) \
    X(finitef) \
    X(nan) \
    X(nanf) \
    X(fmaf) \
    X(fma) \
    X(fdim) \
    X(fdimf) \
    X(fmax) \
    X(fmaxf) \
    X(fmin) \
    X(fminf) \
    X(powf) \
    X(pow) \
    X(sqrt) \
    X(sqrtf) \
    X(cbrtf) \
    X(cbrt) \
    X(fabs) \
    X(fabsf) \
    X(floor) \
    X(floorf) \
    X(ceil) \
    X(ceilf) \
    X(trunc) \
    X(truncf) \
    X(nextafter) \
    X(nextafterf) \
    X(nexttoward) \
    X(nexttowardf) \
    X(nearbyint) \
    X(nearbyintf) \
    X(llround) \
    X(llroundf) \
    X(lround) \
    X(lroundf) \
    X(round) \
    X(roundf) \
    X(llrint) \
    X(llrintf) \
    X(lrint) \
    X(lrintf) \
    X(rint) \
    X(rintf) \
    X(remainder) \
    X(remainderf) \
    X(fmod) \
    X(fmodf) \
    X(modf) \
    X(modff) \
    X(remquo) \
    X(remquof) \
    X(scalbln) \
    X(scalblnf) \
    X(scalbn) \
    X(scalbnf) \
    /* Scalar Exponential Functions */ \
    X(expf) \
    X(exp) \
    X(exp2f) \
    X(exp2) \
    X(exp10f) \
    X(exp10) \
    X(expm1f) \
    X(expm1) \
    X(ldexp) \
    X(ldexpf) \
    X(frexp) \
    X(frexpf) \
    /* Scalar Logarithmic Functions */ \
    X(logf) \
    X(log) \
    X(log2f) \
    X(log2) \
    X(log10f) \
    X(log10) \
    X(log1pf) \
    X(log1p) \
    X(ilogb) \
    X(ilogbf) \
    X(logb) \
    X(logbf) \
    /* Scalar Trigonometric Functions */ \
    X(hypot) \
    X(hypotf) \
    X(sinf) \
    X(sin) \
    X(cosf) \
    X(cos) \
    X(tan) \
    X(tanf) \
    X(sinh) \
    X(sinhf) \
    X(cosh) \
    X(coshf) \
    X(tanh) \
    X(tanhf) \
    X(asin) \
    X(asinf) \
    X(acos) \
    X(acosf) \
    X(atan) \
    X(atanf) \
    X(asinh) \
    X(asinhf) \
    X(acosh) \
    X(acoshf) \
    X(atanh) \
    X(atanhf) \
    X(sinpi) \
    X(sinpif) \
    X(cospi) \
    X(cospif) \
    X(tanpi) \
    X(tanpif) \
    X(sincosf) \
    X(sincos) \
    X(atan2) \
    X(atan2f) \
    /* Scalar Error Functions */ \
    X(erf) \
    X(erff) \
    X(erfinv) \
    X(erfc) \
    X(erfcf) \
    X(erfcinv) \
    /* Scalar Special Functions */ \
    X(cdfnorm) \
    X(cdfnorminv) \
    /* Scalar Complex Number Variant Functions */ \
    X(cexp) \
    X(cexpf) \
    X(cpowf) \
    X(cpow) \
    X(clog) \
    X(clogf) \
    /* Vector Array Variants */ \
    X(vrsa_powf) \
    X(vrsa_cbrtf) \
    X(vrsa_expf) \
    X(vrsa_exp2f) \
    X(vrsa_exp10f) \
    X(vrsa_expm1f) \
    X(vrsa_logf) \
    X(vrsa_log2f) \
    X(vrsa_log10f) \
    X(vrsa_log1pf) \
    X(vrsa_sinf) \
    X(vrsa_cosf) \
    X(vrsa_fabsf) \
    X(vrsa_sqrtf) \
    X(vrsa_linearfracf) \
    X(vrsa_powxf) \
    X(vrsa_sincosf) \
    X(vrsa_acosf) \
    X(vrsa_asinf) \
    X(vrsa_atanf) \
    X(vrsa_coshf) \
    X(vrsa_erff) \
    X(vrsa_tanhf) \
    X(vrsa_tanf) \
    X(vrda_atan) \
    X(vrda_erf) \
    X(vrda_tan) \
    X(vrda_tanh) \
    X(vrda_cosh) \
    X(vrda_erfc) \
    X(vrda_erfinv) \
    X(vrsa_erfcf) \
    X(vrsa_roundf) \
    X(vrda_cdfnorm) \
    X(vrda_cdfnorminv) \
    X(vrda_erfcinv) \
    X(vrsa_addf) \
    X(vrsa_subf) \
    X(vrsa_mulf) \
    X(vrsa_divf) \
    X(vrsa_fmaxf) \
    X(vrsa_fminf) \
    X(vrsa_addfi) \
    X(vrsa_subfi) \
    X(vrsa_mulfi) \
    X(vrsa_divfi) \
    X(vrsa_fmaxfi) \
    X(vrsa_fminfi) \
    X(vrda_pow) \
    X(vrda_cbrt) \
    X(vrda_exp) \
    X(vrda_exp2) \
    X(vrda_exp10) \
    X(vrda_expm1) \
    X(vrda_log) \
    X(vrda_log2) \
    X(vrda_log10) \
    X(vrda_log1p) \
    X(vrda_sin) \
    X(vrda_cos) \
    X(vrda_fabs) \
    X(vrda_sqrt) \
    X(vrda_linearfrac) \
    X(vrda_sincos) \
    X(vrda_round) \
    X(vrda_add) \
    X(vrda_sub) \
    X(vrda_mul) \
    X(vrda_div) \
    X(vrda_fmax) \
    X(vrda_fmin) \
    X(vrda_addi) \
    X(vrda_subi) \
    X(vrda_muli) \
    X(vrda_divi) \
    X(vrda_fmaxi) \
    X(vrda_fmini) \
    X(vrda_powx) \
    /* Vector Functions */ \
    X(vrd2_pow) \
    X(vrd2_powx) \
    X(vrd2_cbrt) \
    X(vrd2_exp) \
    X(vrd2_exp2) \
    X(vrd2_exp10) \
    X(vrd2_log) \
    X(vrd2_log2) \
    X(vrd2_log10) \
    X(vrd2_log1p) \
    X(vrd2_sin) \
    X(vrd2_cos) \
    X(vrd2_sincos) \
    X(vrd2_tan) \
    X(vrd2_cosh) \
    X(vrd2_atan) \
    X(vrd2_atan2) \
    X(vrd2_erf) \
    X(vrd2_erfinv) \
    X(vrd2_sqrt) \
    X(vrd2_fabs) \
    X(vrd2_linearfrac) \
    X(vrd2_erfc) \
    X(vrd2_round) \
    X(vrd2_cdfnorm) \
    X(vrd2_cdfnorminv) \
    X(vrd2_erfcinv) \
    X(vrd4_pow) \
    X(vrd4_powx) \
    X(vrd4_exp) \
    X(vrd4_exp2) \
    X(vrd4_exp10) \
    X(vrd4_log) \
    X(vrd4_log2) \
    X(vrd4_sin) \
    X(vrd4_cos) \
    X(vrd4_tan) \
    X(vrd4_atan) \
    X(vrd4_atan2) \
    X(vrd4_sincos) \
    X(vrd4_erf) \
    X(vrd4_erfinv) \
    X(vrd4_sqrt) \
    X(vrd4_fabs) \
    X(vrd4_linearfrac) \
    X(vrd4_erfc) \
    X(vrd4_round) \
    X(vrd4_cdfnorm) \
    X(vrd4_cdfnorminv) \
    X(vrd4_erfcinv) \
    X(vrd8_pow) \
    X(vrd8_powx) \
    X(vrd8_exp) \
    X(vrd8_exp2) \
    X(vrd8_exp10) \
    X(vrd8_log) \
    X(vrd8_log2) \
    X(vrd8_sin) \
    X(vrd8_cos) \
    X(vrd8_tan) \
    X(vrd8_acos) \
    X(vrd8_cosh) \
    X(vrd8_asin) \
    X(vrd8_atan) \
    X(vrd8_atan2) \
    X(vrd8_sincos) \
    X(vrd8_erf) \
    X(vrd8_linearfrac) \
    X(vrd8_sqrt) \
    X(vrd8_fabs) \
    X(vrd8_erfc) \
    X(vrd8_erfinv) \
    X(vrd8_round) \
    X(vrd8_cdfnorm) \
    X(vrd8_cdfnorminv) \
    X(vrd8_erfcinv) \
    X(vrs4_powf) \
    X(vrs4_powxf) \
    X(vrs4_cbrtf) \
    X(vrs4_expf) \
    X(vrs4_exp2f) \
    X(vrs4_exp10f) \
    X(vrs4_expm1f) \
    X(vrs4_logf) \
    X(vrs4_log2f) \
    X(vrs4_log10f) \
    X(vrs4_log1pf) \
    X(vrs4_sinf) \
    X(vrs4_cosf) \
    X(vrs4_tanf) \
    X(vrs4_coshf) \
    X(vrs4_tanhf) \
    X(vrs4_asinf) \
    X(vrs4_acosf) \
    X(vrs4_atanf) \
    X(vrs4_erff) \
    X(vrs4_fabsf) \
    X(vrs4_sqrtf) \
    X(vrs4_linearfracf) \
    X(vrs4_sincosf) \
    X(vrs4_erfcf) \
    X(vrs4_roundf) \
    X(vrs8_powf) \
    X(vrs8_powxf) \
    X(vrs8_cbrtf) \
    X(vrs8_expf) \
    X(vrs8_exp2f) \
    X(vrs8_exp10f) \
    X(vrs8_logf) \
    X(vrs8_log2f) \
    X(vrs8_log10f) \
    X(vrs8_sinf) \
    X(vrs8_cosf) \
    X(vrs8_tanf) \
    X(vrs8_coshf) \
    X(vrs8_tanhf) \
    X(vrs8_asinf) \
    X(vrs8_acosf) \
    X(vrs8_atanf) \
    X(vrs8_erff) \
    X(vrs8_fabsf) \
    X(vrs8_sqrtf) \
    X(vrs8_linearfracf) \
    X(vrs8_sincosf) \
    X(vrs8_erfcf) \
    X(vrs8_roundf) \
    X(vrs16_powf) \
    X(vrs16_powxf) \
    X(vrs16_expf) \
    X(vrs16_exp10f) \
    X(vrs16_exp2f) \
    X(vrs16_logf) \
    X(vrs16_log2f) \
    X(vrs16_log10f) \
    X(vrs16_sinf) \
    X(vrs16_cosf) \
    X(vrs16_tanf) \
    X(vrs16_tanhf) \
    X(vrd8_tanh) \
    X(vrd2_tanh) \
    X(vrd4_tanh) \
    X(vrs16_coshf) \
    X(vrs16_asinf) \
    X(vrs16_acosf) \
    X(vrs16_atanf) \
    X(vrs16_erff) \
    X(vrs16_sqrtf) \
    X(vrs16_fabsf) \
    X(vrs16_linearfracf) \
    X(vrs16_sincosf) \
    X(vrs16_erfcf) \
    X(vrs16_roundf) \
    X(vrd2_acos) \
    X(vrd4_acos) \
    X(vrda_acos) \
    X(vrd4_cosh) \
    X(vrd2_asin) \
    X(vrd4_asin) \
    X(vrda_asin) \
    /* Stable Sort (Keep this section isolated from other libm content) */ \
    X(stablesort_getsize_64f) \
    X(stablesort_ascend_64f)

#define ALM_FN_MAP(NAME) LIBM_DECL_FN_MAP(NAME);
ALM_FN_MAPS(ALM_FN_MAP)
#undef ALM_FN_MAP

#define ALM_FN_ALIAS(NAME) WEAK_LIBM_ALIAS(NAME, FN_PROTOTYPE(NAME));
ALM_FN_MAPS(ALM_FN_ALIAS)
#undef ALM_FN_ALIAS
#undef ALM_FN_MAPS

/*
 * SWLCSG-2283 & CPUPL-4422 - Weak Aliases with "__" prefix in order
 * to support GLIBC's "-mveclibabi=acml" option.
 *
 * WEAK_LIBM_ALIAS is used to map "amd_<func_name>" to "__<func_name>".
 *
 * GLIBC internally identifies following 13 AOCL Vector functions with "__" prefix:
 *
 * __vrd2_sin, __vrd2_cos, __vrd2_exp, __vrd2_log, __vrd2_log2, __vrd2_log10,
 * __vrs4_sinf, __vrs4_cosf, __vrs4_expf, __vrs4_logf, __vrs4_log2f, __vrs4_log10f
 * and __vrs4_powf
 */
WEAK_LIBM_ALIAS(__vrd2_sin, FN_PROTOTYPE(vrd2_sin));
WEAK_LIBM_ALIAS(__vrd2_cos, FN_PROTOTYPE(vrd2_cos));
WEAK_LIBM_ALIAS(__vrd2_exp, FN_PROTOTYPE(vrd2_exp));
WEAK_LIBM_ALIAS(__vrd2_log, FN_PROTOTYPE(vrd2_log));
WEAK_LIBM_ALIAS(__vrd2_log2, FN_PROTOTYPE(vrd2_log2));
WEAK_LIBM_ALIAS(__vrd2_log10, FN_PROTOTYPE(vrd2_log10));

WEAK_LIBM_ALIAS(__vrs4_sinf, FN_PROTOTYPE(vrs4_sinf));
WEAK_LIBM_ALIAS(__vrs4_cosf, FN_PROTOTYPE(vrs4_cosf));
WEAK_LIBM_ALIAS(__vrs4_expf, FN_PROTOTYPE(vrs4_expf));
WEAK_LIBM_ALIAS(__vrs4_logf, FN_PROTOTYPE(vrs4_logf));
WEAK_LIBM_ALIAS(__vrs4_log2f, FN_PROTOTYPE(vrs4_log2f));
WEAK_LIBM_ALIAS(__vrs4_log10f, FN_PROTOTYPE(vrs4_log10f));

WEAK_LIBM_ALIAS(__vrs4_powf, FN_PROTOTYPE(vrs4_powf));

