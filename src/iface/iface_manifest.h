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
 * Each function is ALM_IFACE_<name> as ALM_IFACE(<variants>, <uarchs>).
 * iface_template.c is compiled with -DALM_FUNC=<name>.
 *
 * | VARIANTS      | UARCHS  | Usage                                           |
 * |---------------|---------|-------------------------------------------------|
 * | ALL           | ALL     | all scalar, vector, array variants exist        |
 * |               |         | for d and f. vrs16 and vrd8 use the Zen4 symbol |
 * |               |         | on DEFAULT, ZEN, ZEN2, and ZEN3 uarch.          |
 * | SCALAR        | ALL     | only scalar variants exist for d and f.         |
 * | ARRAY         | ALL     | only array variants exist for d and f.          |
 * | SCALAR_REF    | DEFAULT | scalar d and f use the reference kernel.        |
 * | CUSTOM_<NAME> | ALL     | define ALM_IFACE_VARIANTS_CUSTOM_<NAME> and     |
 * |               |         | pass CUSTOM_<NAME> as the first argument.       |
 *
 * Keep the names in sync with ALM_IFACE_FUNCS in src/iface/CMakeLists.txt
 */

#ifndef __ALM_IFACE_MANIFEST_H__
#define __ALM_IFACE_MANIFEST_H__

#define ALM_IFACE_acos           ALM_IFACE(ALL, ALL)

#define ALM_IFACE_acosh          ALM_IFACE(SCALAR, ALL)

#define ALM_IFACE_add            ALM_IFACE(ARRAY, ALL)

#define ALM_IFACE_VARIANTS_CUSTOM_ADDI(X)      \
    X(VECT_SP_ARR, vrsa_addfi, ROW) \
    X(VECT_DP_ARR, vrda_addi,  ROW) // Naming convention <func>fi (not <func>if).
#define ALM_IFACE_addi           ALM_IFACE(CUSTOM_ADDI, ALL)

#define ALM_IFACE_asin           ALM_IFACE(ALL, ALL)

#define ALM_IFACE_asinh          ALM_IFACE(SCALAR, ALL)

#define ALM_IFACE_atan           ALM_IFACE(ALL, ALL)

#define ALM_IFACE_atanh          ALM_IFACE(SCALAR, ALL)

#define ALM_IFACE_VARIANTS_CUSTOM_CDFNORM(X)                            \
    X(SCAL_DP,     ALM_IFACE_DP,                       ROW)  \
    X(VECT_DP_2,   ALM_IFACE_CAT(vrd2_, ALM_IFACE_DP), ROW)  \
    X(VECT_DP_4,   ALM_IFACE_CAT(vrd4_, ALM_IFACE_DP), ROW)  \
    X(VECT_DP_8,   ALM_IFACE_CAT(vrd8_, ALM_IFACE_DP), WIDE) \
    X(VECT_DP_ARR, ALM_IFACE_CAT(vrda_, ALM_IFACE_DP), ROW) // Double only. No float slots.
#define ALM_IFACE_cdfnorm        ALM_IFACE(CUSTOM_CDFNORM, ALL)

#define ALM_IFACE_VARIANTS_CUSTOM_CDFNORMINV(X)                         \
    X(SCAL_DP,     ALM_IFACE_DP,                       ROW)  \
    X(VECT_DP_2,   ALM_IFACE_CAT(vrd2_, ALM_IFACE_DP), ROW)  \
    X(VECT_DP_4,   ALM_IFACE_CAT(vrd4_, ALM_IFACE_DP), ROW)  \
    X(VECT_DP_8,   ALM_IFACE_CAT(vrd8_, ALM_IFACE_DP), WIDE) \
    X(VECT_DP_ARR, ALM_IFACE_CAT(vrda_, ALM_IFACE_DP), ROW) // Double only. No float slots.
#define ALM_IFACE_cdfnorminv     ALM_IFACE(CUSTOM_CDFNORMINV, ALL)

#define ALM_IFACE_ceil           ALM_IFACE(SCALAR, ALL)

#define ALM_IFACE_VARIANTS_CUSTOM_CEXP(X)          \
    X(SCAL_SP_CMPLX, ALM_IFACE_SP, ROW) \
    X(SCAL_DP_CMPLX, ALM_IFACE_DP, ROW) // Complex scalar slots.
#define ALM_IFACE_cexp           ALM_IFACE(CUSTOM_CEXP, ALL)

#define ALM_IFACE_VARIANTS_CUSTOM_CLOG(X)          \
    X(SCAL_SP_CMPLX, ALM_IFACE_SP, ROW) \
    X(SCAL_DP_CMPLX, ALM_IFACE_DP, ROW) // Complex scalar slots.
#define ALM_IFACE_clog           ALM_IFACE(CUSTOM_CLOG, ALL)

#define ALM_IFACE_copysign       ALM_IFACE(SCALAR, ALL)

#define ALM_IFACE_cos            ALM_IFACE(ALL, ALL)

#define ALM_IFACE_cosh           ALM_IFACE(ALL, ALL)

#define ALM_IFACE_cospi          ALM_IFACE(SCALAR_REF, DEFAULT)

#define ALM_IFACE_VARIANTS_CUSTOM_CPOW(X)          \
    X(SCAL_SP_CMPLX, ALM_IFACE_SP, ROW) \
    X(SCAL_DP_CMPLX, ALM_IFACE_DP, ROW) // Complex scalar slots.
#define ALM_IFACE_cpow           ALM_IFACE(CUSTOM_CPOW, ALL)

#define ALM_IFACE_div            ALM_IFACE(ARRAY, ALL)

#define ALM_IFACE_VARIANTS_CUSTOM_DIVI(X)      \
    X(VECT_SP_ARR, vrsa_divfi, ROW) \
    X(VECT_DP_ARR, vrda_divi,  ROW) // Naming convention <func>fi (not <func>if).
#define ALM_IFACE_divi           ALM_IFACE(CUSTOM_DIVI, ALL)

#define ALM_IFACE_erf            ALM_IFACE(ALL, ALL)

#define ALM_IFACE_erfc           ALM_IFACE(ALL, ALL)

#define ALM_IFACE_VARIANTS_CUSTOM_ERFCINV(X)                            \
    X(SCAL_DP,     ALM_IFACE_DP,                       ROW)  \
    X(VECT_DP_2,   ALM_IFACE_CAT(vrd2_, ALM_IFACE_DP), ROW)  \
    X(VECT_DP_4,   ALM_IFACE_CAT(vrd4_, ALM_IFACE_DP), ROW)  \
    X(VECT_DP_8,   ALM_IFACE_CAT(vrd8_, ALM_IFACE_DP), WIDE) \
    X(VECT_DP_ARR, ALM_IFACE_CAT(vrda_, ALM_IFACE_DP), ROW) // Double only. No float slots.
#define ALM_IFACE_erfcinv        ALM_IFACE(CUSTOM_ERFCINV, ALL)

#define ALM_IFACE_VARIANTS_CUSTOM_ERFINV(X)                             \
    X(SCAL_DP,     ALM_IFACE_DP,                       ROW)  \
    X(VECT_DP_2,   ALM_IFACE_CAT(vrd2_, ALM_IFACE_DP), ROW)  \
    X(VECT_DP_4,   ALM_IFACE_CAT(vrd4_, ALM_IFACE_DP), ROW)  \
    X(VECT_DP_8,   ALM_IFACE_CAT(vrd8_, ALM_IFACE_DP), WIDE) \
    X(VECT_DP_ARR, ALM_IFACE_CAT(vrda_, ALM_IFACE_DP), ROW) // Double only. No float slots.
#define ALM_IFACE_erfinv         ALM_IFACE(CUSTOM_ERFINV, ALL)

#define ALM_IFACE_exp            ALM_IFACE(ALL, ALL)

#define ALM_IFACE_exp10          ALM_IFACE(ALL, ALL)

#define ALM_IFACE_exp2           ALM_IFACE(ALL, ALL)

#define ALM_IFACE_fabs           ALM_IFACE(ALL, ALL)

#define ALM_IFACE_finite         ALM_IFACE(SCALAR_REF, DEFAULT)

#define ALM_IFACE_floor          ALM_IFACE(SCALAR, ALL)

#define ALM_IFACE_VARIANTS_CUSTOM_FMAX(X)                              \
    X(SCAL_SP,     ALM_IFACE_SP,                       ROW) \
    X(SCAL_DP,     ALM_IFACE_DP,                       ROW) \
    X(VECT_SP_ARR, ALM_IFACE_CAT(vrsa_, ALM_IFACE_SP), ROW) \
    X(VECT_DP_ARR, ALM_IFACE_CAT(vrda_, ALM_IFACE_DP), ROW) // Scalar and array only.
#define ALM_IFACE_fmax           ALM_IFACE(CUSTOM_FMAX, ALL)

#define ALM_IFACE_VARIANTS_CUSTOM_FMAXI(X)      \
    X(VECT_SP_ARR, vrsa_fmaxfi, ROW) \
    X(VECT_DP_ARR, vrda_fmaxi,  ROW) // Naming convention <func>fi (not <func>if).
#define ALM_IFACE_fmaxi          ALM_IFACE(CUSTOM_FMAXI, ALL)

#define ALM_IFACE_VARIANTS_CUSTOM_FMIN(X)                              \
    X(SCAL_SP,     ALM_IFACE_SP,                       ROW) \
    X(SCAL_DP,     ALM_IFACE_DP,                       ROW) \
    X(VECT_SP_ARR, ALM_IFACE_CAT(vrsa_, ALM_IFACE_SP), ROW) \
    X(VECT_DP_ARR, ALM_IFACE_CAT(vrda_, ALM_IFACE_DP), ROW) // Scalar and array only.
#define ALM_IFACE_fmin           ALM_IFACE(CUSTOM_FMIN, ALL)

#define ALM_IFACE_VARIANTS_CUSTOM_FMINI(X)      \
    X(VECT_SP_ARR, vrsa_fminfi, ROW) \
    X(VECT_DP_ARR, vrda_fmini,  ROW) // Naming convention <func>fi (not <func>if).
#define ALM_IFACE_fmini          ALM_IFACE(CUSTOM_FMINI, ALL)

#define ALM_IFACE_fmod           ALM_IFACE(SCALAR, ALL)

#define ALM_IFACE_frexp          ALM_IFACE(SCALAR_REF, DEFAULT)

#define ALM_IFACE_hypot          ALM_IFACE(SCALAR, ALL)

#define ALM_IFACE_ilogb          ALM_IFACE(SCALAR, ALL)

#define ALM_IFACE_ldexp          ALM_IFACE(SCALAR, ALL)

#define ALM_IFACE_VARIANTS_CUSTOM_LINEARFRAC(X)                          \
    X(VECT_SP_4,   ALM_IFACE_CAT(vrs4_,  ALM_IFACE_SP), ROW)  \
    X(VECT_SP_8,   ALM_IFACE_CAT(vrs8_,  ALM_IFACE_SP), ROW)  \
    X(VECT_SP_16,  ALM_IFACE_CAT(vrs16_, ALM_IFACE_SP), WIDE) \
    X(VECT_DP_2,   ALM_IFACE_CAT(vrd2_,  ALM_IFACE_DP), ROW)  \
    X(VECT_DP_4,   ALM_IFACE_CAT(vrd4_,  ALM_IFACE_DP), ROW)  \
    X(VECT_DP_8,   ALM_IFACE_CAT(vrd8_,  ALM_IFACE_DP), WIDE) \
    X(VECT_SP_ARR, ALM_IFACE_CAT(vrsa_,  ALM_IFACE_SP), ROW)  \
    X(VECT_DP_ARR, ALM_IFACE_CAT(vrda_,  ALM_IFACE_DP), ROW) // No scalar slots.
#define ALM_IFACE_linearfrac     ALM_IFACE(CUSTOM_LINEARFRAC, ALL)

#define ALM_IFACE_llrint         ALM_IFACE(SCALAR_REF, DEFAULT)

#define ALM_IFACE_llround        ALM_IFACE(SCALAR, ALL)

#define ALM_IFACE_log            ALM_IFACE(ALL, ALL)

#define ALM_IFACE_log2           ALM_IFACE(ALL, ALL)

#define ALM_IFACE_logb           ALM_IFACE(SCALAR, ALL)

#define ALM_IFACE_lrint          ALM_IFACE(SCALAR_REF, DEFAULT)

#define ALM_IFACE_lround         ALM_IFACE(SCALAR, ALL)

#define ALM_IFACE_modf           ALM_IFACE(SCALAR_REF, DEFAULT)

#define ALM_IFACE_mul            ALM_IFACE(ARRAY, ALL)

#define ALM_IFACE_VARIANTS_CUSTOM_MULI(X)      \
    X(VECT_SP_ARR, vrsa_mulfi, ROW) \
    X(VECT_DP_ARR, vrda_muli,  ROW) // Naming convention <func>fi (not <func>if).
#define ALM_IFACE_muli           ALM_IFACE(CUSTOM_MULI, ALL)

#define ALM_IFACE_nan            ALM_IFACE(SCALAR_REF, DEFAULT)

#define ALM_IFACE_nextafter      ALM_IFACE(SCALAR_REF, DEFAULT)

#define ALM_IFACE_nexttoward     ALM_IFACE(SCALAR_REF, DEFAULT)

#define ALM_IFACE_pow            ALM_IFACE(ALL, ALL)

#define ALM_IFACE_VARIANTS_CUSTOM_POWX(X)                                \
    X(VECT_SP_4,   ALM_IFACE_CAT(vrs4_,  ALM_IFACE_SP), ROW)  \
    X(VECT_SP_8,   ALM_IFACE_CAT(vrs8_,  ALM_IFACE_SP), ROW)  \
    X(VECT_SP_16,  ALM_IFACE_CAT(vrs16_, ALM_IFACE_SP), WIDE) \
    X(VECT_DP_2,   ALM_IFACE_CAT(vrd2_,  ALM_IFACE_DP), ROW)  \
    X(VECT_DP_4,   ALM_IFACE_CAT(vrd4_,  ALM_IFACE_DP), ROW)  \
    X(VECT_DP_8,   ALM_IFACE_CAT(vrd8_,  ALM_IFACE_DP), WIDE) \
    X(VECT_SP_ARR, ALM_IFACE_CAT(vrsa_,  ALM_IFACE_SP), ROW)  \
    X(VECT_DP_ARR, ALM_IFACE_CAT(vrda_,  ALM_IFACE_DP), ROW) // No scalar slots.
#define ALM_IFACE_powx           ALM_IFACE(CUSTOM_POWX, ALL)

#define ALM_IFACE_remainder      ALM_IFACE(SCALAR, ALL)

#define ALM_IFACE_remquo         ALM_IFACE(SCALAR_REF, DEFAULT)

#define ALM_IFACE_rint           ALM_IFACE(SCALAR_REF, DEFAULT)

#define ALM_IFACE_round          ALM_IFACE(ALL, ALL)

#define ALM_IFACE_scalbln        ALM_IFACE(SCALAR_REF, DEFAULT)

#define ALM_IFACE_scalbn         ALM_IFACE(SCALAR_REF, DEFAULT)

#define ALM_IFACE_sin            ALM_IFACE(ALL, ALL)

#define ALM_IFACE_sincos         ALM_IFACE(ALL, ALL)

#define ALM_IFACE_sinh           ALM_IFACE(SCALAR, ALL)

#define ALM_IFACE_sinpi          ALM_IFACE(SCALAR_REF, DEFAULT)

#define ALM_IFACE_sub            ALM_IFACE(ARRAY, ALL)

#define ALM_IFACE_VARIANTS_CUSTOM_SUBI(X)      \
    X(VECT_SP_ARR, vrsa_subfi, ROW) \
    X(VECT_DP_ARR, vrda_subi,  ROW) // Naming convention <func>fi (not <func>if).
#define ALM_IFACE_subi           ALM_IFACE(CUSTOM_SUBI, ALL)

#define ALM_IFACE_tanh           ALM_IFACE(ALL, ALL)

#define ALM_IFACE_tanpi          ALM_IFACE(SCALAR_REF, DEFAULT)

#define ALM_IFACE_trunc          ALM_IFACE(SCALAR, ALL)

#endif /* __ALM_IFACE_MANIFEST_H__ */
