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
 * Slot list for each function. iface_template.c is compiled with
 * -DALM_FUNC=<name> and uses ALM_IFACE_SLOTS_<name>.
 *
 * Presets:
 * ALM_IFACE_ALL_SLOTS : all scalar, vector, array variants exist for d and f.
 * vrs16 and vrd8 use the Zen4 symbol on DEFAULT, ZEN, ZEN2, and ZEN3 uarch.
 *
 * ALM_IFACE_SCALAR_SLOTS : only scalar variants exist for d and f.
 *
 * ALM_IFACE_ARRAY_SLOTS : only array variants exist for d and f.
 *
 * For exceptions that don't fit any preset, define ALM_IFACE_SLOTS_<name> as its own list.
 *
 * Keep the names in sync with ALM_IFACE_FUNCS in src/iface/CMakeLists.txt
 */

#ifndef __ALM_IFACE_MANIFEST_H__
#define __ALM_IFACE_MANIFEST_H__

#define ALM_IFACE_SLOTS_acos     ALM_IFACE_ALL_SLOTS
#define ALM_IFACE_SLOTS_acosh    ALM_IFACE_SCALAR_SLOTS
#define ALM_IFACE_SLOTS_add      ALM_IFACE_ARRAY_SLOTS
#define ALM_IFACE_SLOTS_addi(X)                                   \
    X(VECT_SP_ARR, vrsa_addfi, ROW)                               \
    X(VECT_DP_ARR, vrda_addi,  ROW) // Naming convention <func>fi (not <func>if).
#define ALM_IFACE_SLOTS_asin     ALM_IFACE_ALL_SLOTS
#define ALM_IFACE_SLOTS_asinh    ALM_IFACE_SCALAR_SLOTS
#define ALM_IFACE_SLOTS_atan     ALM_IFACE_ALL_SLOTS
#define ALM_IFACE_SLOTS_atanh    ALM_IFACE_SCALAR_SLOTS
#define ALM_IFACE_SLOTS_cdfnorm(X)                                \
    X(SCAL_DP,     ALM_IFACE_DP,                       ROW)       \
    X(VECT_DP_2,   ALM_IFACE_CAT(vrd2_, ALM_IFACE_DP), ROW)       \
    X(VECT_DP_4,   ALM_IFACE_CAT(vrd4_, ALM_IFACE_DP), ROW)       \
    X(VECT_DP_8,   ALM_IFACE_CAT(vrd8_, ALM_IFACE_DP), WIDE)      \
    X(VECT_DP_ARR, ALM_IFACE_CAT(vrda_, ALM_IFACE_DP), ROW) // Double only. No float slots.
#define ALM_IFACE_SLOTS_cdfnorminv(X)                             \
    X(SCAL_DP,     ALM_IFACE_DP,                       ROW)       \
    X(VECT_DP_2,   ALM_IFACE_CAT(vrd2_, ALM_IFACE_DP), ROW)       \
    X(VECT_DP_4,   ALM_IFACE_CAT(vrd4_, ALM_IFACE_DP), ROW)       \
    X(VECT_DP_8,   ALM_IFACE_CAT(vrd8_, ALM_IFACE_DP), WIDE)      \
    X(VECT_DP_ARR, ALM_IFACE_CAT(vrda_, ALM_IFACE_DP), ROW) // Double only. No float slots.
#define ALM_IFACE_SLOTS_ceil     ALM_IFACE_SCALAR_SLOTS
#define ALM_IFACE_SLOTS_cexp(X)                                   \
    X(SCAL_SP_CMPLX, ALM_IFACE_SP, ROW)                           \
    X(SCAL_DP_CMPLX, ALM_IFACE_DP, ROW) // Complex scalar slots.
#define ALM_IFACE_SLOTS_clog(X)                                   \
    X(SCAL_SP_CMPLX, ALM_IFACE_SP, ROW)                           \
    X(SCAL_DP_CMPLX, ALM_IFACE_DP, ROW) // Complex scalar slots.
#define ALM_IFACE_SLOTS_copysign ALM_IFACE_SCALAR_SLOTS
#define ALM_IFACE_SLOTS_cos      ALM_IFACE_ALL_SLOTS
#define ALM_IFACE_SLOTS_cosh     ALM_IFACE_ALL_SLOTS
#define ALM_IFACE_SLOTS_cpow(X)                                   \
    X(SCAL_SP_CMPLX, ALM_IFACE_SP, ROW)                           \
    X(SCAL_DP_CMPLX, ALM_IFACE_DP, ROW) // Complex scalar slots.
#define ALM_IFACE_SLOTS_div      ALM_IFACE_ARRAY_SLOTS
#define ALM_IFACE_SLOTS_divi(X)                                   \
    X(VECT_SP_ARR, vrsa_divfi, ROW)                               \
    X(VECT_DP_ARR, vrda_divi,  ROW) // Naming convention <func>fi (not <func>if).
#define ALM_IFACE_SLOTS_erf      ALM_IFACE_ALL_SLOTS
#define ALM_IFACE_SLOTS_erfc     ALM_IFACE_ALL_SLOTS
#define ALM_IFACE_SLOTS_erfcinv(X)                                \
    X(SCAL_DP,     ALM_IFACE_DP,                       ROW)       \
    X(VECT_DP_2,   ALM_IFACE_CAT(vrd2_, ALM_IFACE_DP), ROW)       \
    X(VECT_DP_4,   ALM_IFACE_CAT(vrd4_, ALM_IFACE_DP), ROW)       \
    X(VECT_DP_8,   ALM_IFACE_CAT(vrd8_, ALM_IFACE_DP), WIDE)      \
    X(VECT_DP_ARR, ALM_IFACE_CAT(vrda_, ALM_IFACE_DP), ROW) // Double only. No float slots.
#define ALM_IFACE_SLOTS_erfinv(X)                                 \
    X(SCAL_DP,     ALM_IFACE_DP,                       ROW)       \
    X(VECT_DP_2,   ALM_IFACE_CAT(vrd2_, ALM_IFACE_DP), ROW)       \
    X(VECT_DP_4,   ALM_IFACE_CAT(vrd4_, ALM_IFACE_DP), ROW)       \
    X(VECT_DP_8,   ALM_IFACE_CAT(vrd8_, ALM_IFACE_DP), WIDE)      \
    X(VECT_DP_ARR, ALM_IFACE_CAT(vrda_, ALM_IFACE_DP), ROW) // Double only. No float slots.
#define ALM_IFACE_SLOTS_exp      ALM_IFACE_ALL_SLOTS
#define ALM_IFACE_SLOTS_exp10    ALM_IFACE_ALL_SLOTS
#define ALM_IFACE_SLOTS_exp2     ALM_IFACE_ALL_SLOTS
#define ALM_IFACE_SLOTS_fabs     ALM_IFACE_ALL_SLOTS
#define ALM_IFACE_SLOTS_floor    ALM_IFACE_SCALAR_SLOTS
#define ALM_IFACE_SLOTS_fmax(X)                                   \
    X(SCAL_SP,     ALM_IFACE_SP,                       ROW)       \
    X(SCAL_DP,     ALM_IFACE_DP,                       ROW)       \
    X(VECT_SP_ARR, ALM_IFACE_CAT(vrsa_, ALM_IFACE_SP), ROW)       \
    X(VECT_DP_ARR, ALM_IFACE_CAT(vrda_, ALM_IFACE_DP), ROW) // Scalar and array only.
#define ALM_IFACE_SLOTS_fmaxi(X)                                  \
    X(VECT_SP_ARR, vrsa_fmaxfi, ROW)                              \
    X(VECT_DP_ARR, vrda_fmaxi,  ROW) // Naming convention <func>fi (not <func>if).
#define ALM_IFACE_SLOTS_fmin(X)                                   \
    X(SCAL_SP,     ALM_IFACE_SP,                       ROW)       \
    X(SCAL_DP,     ALM_IFACE_DP,                       ROW)       \
    X(VECT_SP_ARR, ALM_IFACE_CAT(vrsa_, ALM_IFACE_SP), ROW)       \
    X(VECT_DP_ARR, ALM_IFACE_CAT(vrda_, ALM_IFACE_DP), ROW) // Scalar and array only.
#define ALM_IFACE_SLOTS_fmini(X)                                  \
    X(VECT_SP_ARR, vrsa_fminfi, ROW)                              \
    X(VECT_DP_ARR, vrda_fmini,  ROW) // Naming convention <func>fi (not <func>if).
#define ALM_IFACE_SLOTS_fmod     ALM_IFACE_SCALAR_SLOTS
#define ALM_IFACE_SLOTS_hypot    ALM_IFACE_SCALAR_SLOTS
#define ALM_IFACE_SLOTS_ilogb    ALM_IFACE_SCALAR_SLOTS
#define ALM_IFACE_SLOTS_ldexp    ALM_IFACE_SCALAR_SLOTS
#define ALM_IFACE_SLOTS_linearfrac(X)                             \
    X(VECT_SP_4,   ALM_IFACE_CAT(vrs4_,  ALM_IFACE_SP), ROW)      \
    X(VECT_SP_8,   ALM_IFACE_CAT(vrs8_,  ALM_IFACE_SP), ROW)      \
    X(VECT_SP_16,  ALM_IFACE_CAT(vrs16_, ALM_IFACE_SP), WIDE)     \
    X(VECT_DP_2,   ALM_IFACE_CAT(vrd2_,  ALM_IFACE_DP), ROW)      \
    X(VECT_DP_4,   ALM_IFACE_CAT(vrd4_,  ALM_IFACE_DP), ROW)      \
    X(VECT_DP_8,   ALM_IFACE_CAT(vrd8_,  ALM_IFACE_DP), WIDE)     \
    X(VECT_SP_ARR, ALM_IFACE_CAT(vrsa_,  ALM_IFACE_SP), ROW)      \
    X(VECT_DP_ARR, ALM_IFACE_CAT(vrda_,  ALM_IFACE_DP), ROW) // No scalar slots.
#define ALM_IFACE_SLOTS_llround  ALM_IFACE_SCALAR_SLOTS
#define ALM_IFACE_SLOTS_log      ALM_IFACE_ALL_SLOTS
#define ALM_IFACE_SLOTS_log2     ALM_IFACE_ALL_SLOTS
#define ALM_IFACE_SLOTS_logb     ALM_IFACE_SCALAR_SLOTS
#define ALM_IFACE_SLOTS_lround   ALM_IFACE_SCALAR_SLOTS
#define ALM_IFACE_SLOTS_mul      ALM_IFACE_ARRAY_SLOTS
#define ALM_IFACE_SLOTS_muli(X)                                   \
    X(VECT_SP_ARR, vrsa_mulfi, ROW)                               \
    X(VECT_DP_ARR, vrda_muli,  ROW) // Naming convention <func>fi (not <func>if).
#define ALM_IFACE_SLOTS_pow      ALM_IFACE_ALL_SLOTS
#define ALM_IFACE_SLOTS_powx(X)                                   \
    X(VECT_SP_4,   ALM_IFACE_CAT(vrs4_,  ALM_IFACE_SP), ROW)      \
    X(VECT_SP_8,   ALM_IFACE_CAT(vrs8_,  ALM_IFACE_SP), ROW)      \
    X(VECT_SP_16,  ALM_IFACE_CAT(vrs16_, ALM_IFACE_SP), WIDE)     \
    X(VECT_DP_2,   ALM_IFACE_CAT(vrd2_,  ALM_IFACE_DP), ROW)      \
    X(VECT_DP_4,   ALM_IFACE_CAT(vrd4_,  ALM_IFACE_DP), ROW)      \
    X(VECT_DP_8,   ALM_IFACE_CAT(vrd8_,  ALM_IFACE_DP), WIDE)     \
    X(VECT_SP_ARR, ALM_IFACE_CAT(vrsa_,  ALM_IFACE_SP), ROW)      \
    X(VECT_DP_ARR, ALM_IFACE_CAT(vrda_,  ALM_IFACE_DP), ROW) // No scalar slots.
#define ALM_IFACE_SLOTS_remainder ALM_IFACE_SCALAR_SLOTS
#define ALM_IFACE_SLOTS_round    ALM_IFACE_ALL_SLOTS
#define ALM_IFACE_SLOTS_sin      ALM_IFACE_ALL_SLOTS
#define ALM_IFACE_SLOTS_sincos   ALM_IFACE_ALL_SLOTS
#define ALM_IFACE_SLOTS_sinh     ALM_IFACE_SCALAR_SLOTS
#define ALM_IFACE_SLOTS_sub      ALM_IFACE_ARRAY_SLOTS
#define ALM_IFACE_SLOTS_subi(X)                                   \
    X(VECT_SP_ARR, vrsa_subfi, ROW)                               \
    X(VECT_DP_ARR, vrda_subi,  ROW) // Naming convention <func>fi (not <func>if).
#define ALM_IFACE_SLOTS_tanh     ALM_IFACE_ALL_SLOTS
#define ALM_IFACE_SLOTS_trunc    ALM_IFACE_SCALAR_SLOTS

#endif /* __ALM_IFACE_MANIFEST_H__ */
