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
 * Compiled once per function with -DALM_FUNC=<name>. The manifest entry
 * ALM_IFACE_<name> is ALM_IFACE(<variants>, <uarchs>).
 */

#include <libm_macros.h>
#include <libm/amd_funcs_internal.h>
#include <libm/iface.h>
#include <libm/entry_pt.h>
#include <libm/arch/all.h>

#ifndef ALM_FUNC
#  error "Compile with -DALM_FUNC=<name>."
#endif

#define ALM_IFACE_CAT_(a, b) a##b
#define ALM_IFACE_CAT(a, b)  ALM_IFACE_CAT_(a, b)

#define ALM_IFACE_NAME ALM_FUNC

/* Double stem is the function name. Float stem is that name with f appended. */
#define ALM_IFACE_DP ALM_IFACE_NAME
#define ALM_IFACE_SP ALM_IFACE_CAT(ALM_IFACE_NAME, f)

/* Variant policies:
*   ROW    this uarch's arch symbol
*   WIDE   Zen4 symbol on DEFAULT, ZEN, ZEN2, and ZEN3, else this uarch
*
* Exception cases:
*   REF    amd_ref symbol. Ignores the uarch token.
*/
#define ALM_IFACE(VARIANTS, UARCHS) (VARIANTS, UARCHS)

#define ALM_IFACE_VARIANTS_ALL(X)                                 \
    X(SCAL_SP,     ALM_IFACE_SP,                         ROW)     \
    X(SCAL_DP,     ALM_IFACE_DP,                         ROW)     \
    X(VECT_SP_4,   ALM_IFACE_CAT(vrs4_,  ALM_IFACE_SP),  ROW)     \
    X(VECT_SP_8,   ALM_IFACE_CAT(vrs8_,  ALM_IFACE_SP),  ROW)     \
    X(VECT_SP_16,  ALM_IFACE_CAT(vrs16_, ALM_IFACE_SP),  WIDE)    \
    X(VECT_DP_2,   ALM_IFACE_CAT(vrd2_,  ALM_IFACE_DP),  ROW)     \
    X(VECT_DP_4,   ALM_IFACE_CAT(vrd4_,  ALM_IFACE_DP),  ROW)     \
    X(VECT_DP_8,   ALM_IFACE_CAT(vrd8_,  ALM_IFACE_DP),  WIDE)    \
    X(VECT_SP_ARR, ALM_IFACE_CAT(vrsa_,  ALM_IFACE_SP),  ROW)     \
    X(VECT_DP_ARR, ALM_IFACE_CAT(vrda_,  ALM_IFACE_DP),  ROW)

#define ALM_IFACE_VARIANTS_SCALAR(X)                              \
    X(SCAL_SP, ALM_IFACE_SP, ROW)                                 \
    X(SCAL_DP, ALM_IFACE_DP, ROW)

#define ALM_IFACE_VARIANTS_SCALAR_REF(X)                          \
    X(SCAL_SP, ALM_IFACE_SP, REF)                                 \
    X(SCAL_DP, ALM_IFACE_DP, REF)

#define ALM_IFACE_VARIANTS_ARRAY(X)                               \
    X(VECT_SP_ARR, ALM_IFACE_CAT(vrsa_, ALM_IFACE_SP), ROW)       \
    X(VECT_DP_ARR, ALM_IFACE_CAT(vrda_, ALM_IFACE_DP), ROW)

#include "iface_manifest.h"

#define ALM_IFACE_ID ALM_IFACE_CAT(ALM_IFACE_, ALM_FUNC)

/* Read one side of ALM_IFACE(<variants>, <uarchs>). */
#define ALM_IFACE_GET_VARIANTS(spec) ALM_IFACE_GET_VARIANTS_I spec
#define ALM_IFACE_GET_VARIANTS_I(VARIANTS, UARCHS) ALM_IFACE_VARIANTS_##VARIANTS
#define ALM_IFACE_GET_UARCHS(spec) ALM_IFACE_GET_UARCHS_I spec
#define ALM_IFACE_GET_UARCHS_I(VARIANTS, UARCHS) ALM_IFACE_UARCHS_##UARCHS

#define ALM_IFACE_PROTO(fn)  LIBM_IFACE_PROTO(fn)
#define ALM_IFACE_EP(fn)     G_ENTRY_PT_PTR(fn)

#define ALM_IFACE_POL_ROW(ARCH, WIDE, VARIANT, SYM) \
    [ALM_FUNC_##VARIANT] = &ALM_PROTO_ARCH_##ARCH(SYM),

#define ALM_IFACE_POL_WIDE(ARCH, WIDE, VARIANT, SYM) \
    [ALM_FUNC_##VARIANT] = &ALM_PROTO_ARCH_##WIDE(SYM),

#define ALM_IFACE_POL_REF(ARCH, WIDE, VARIANT, SYM) \
    [ALM_FUNC_##VARIANT] = &ALM_PROTO_REF(SYM),

/* ARCH is this uarch's arch token. WIDE is the Zen4 token on older uarchs.
 * For a new uarch, create the adapter below and add it to ALM_IFACE_UARCHS_ALL.
 */
#define ALM_IFACE_ADAPT_DEFAULT(VARIANT, SYM, POLICY) \
    ALM_IFACE_POL_##POLICY(AVX2, ZN4, VARIANT, SYM)
#define ALM_IFACE_ADAPT_AVX512(VARIANT, SYM, POLICY) \
    ALM_IFACE_POL_##POLICY(AVX512, AVX512, VARIANT, SYM)
#define ALM_IFACE_ADAPT_ZEN(VARIANT, SYM, POLICY) \
    ALM_IFACE_POL_##POLICY(ZN, ZN4, VARIANT, SYM)
#define ALM_IFACE_ADAPT_ZEN2(VARIANT, SYM, POLICY) \
    ALM_IFACE_POL_##POLICY(ZN2, ZN4, VARIANT, SYM)
#define ALM_IFACE_ADAPT_ZEN3(VARIANT, SYM, POLICY) \
    ALM_IFACE_POL_##POLICY(ZN3, ZN4, VARIANT, SYM)
#define ALM_IFACE_ADAPT_ZEN4(VARIANT, SYM, POLICY) \
    ALM_IFACE_POL_##POLICY(ZN4, ZN4, VARIANT, SYM)
#define ALM_IFACE_ADAPT_ZEN5(VARIANT, SYM, POLICY) \
    ALM_IFACE_POL_##POLICY(ZN5, ZN5, VARIANT, SYM)
#define ALM_IFACE_ADAPT_ZEN6(VARIANT, SYM, POLICY) \
    ALM_IFACE_POL_##POLICY(ZN6, ZN6, VARIANT, SYM)

#define ALM_IFACE_UARCH(VER, ADAPT) \
    [ALM_UARCH_VER_##VER] = { ALM_IFACE_GET_VARIANTS(ALM_IFACE_ID)(ADAPT) },

#define ALM_IFACE_UARCHS_ALL(X) \
    X(DEFAULT, ALM_IFACE_ADAPT_DEFAULT) \
    X(AVX512,  ALM_IFACE_ADAPT_AVX512)  \
    X(ZEN,     ALM_IFACE_ADAPT_ZEN)     \
    X(ZEN2,    ALM_IFACE_ADAPT_ZEN2)    \
    X(ZEN3,    ALM_IFACE_ADAPT_ZEN3)    \
    X(ZEN4,    ALM_IFACE_ADAPT_ZEN4)    \
    X(ZEN5,    ALM_IFACE_ADAPT_ZEN5)    \
    X(ZEN6,    ALM_IFACE_ADAPT_ZEN6)

#define ALM_IFACE_UARCHS_DEFAULT(X) \
    X(DEFAULT, ALM_IFACE_ADAPT_DEFAULT)

static const struct alm_arch_funcs ALM_IFACE_CAT(__arch_funcs_, ALM_IFACE_NAME) = {
    .def_arch = ALM_UARCH_VER_DEFAULT,
    .funcs = {
        /* e.g. ALM_IFACE_GET_UARCHS -> ALM_IFACE_UARCHS_ALL(ALM_IFACE_UARCH). */
        ALM_IFACE_GET_UARCHS(ALM_IFACE_ID)(ALM_IFACE_UARCH)
    },
};

#define ALM_IFACE_EP_VARIANT(VARIANT, SYM, POLICY) \
    [ALM_FUNC_##VARIANT] = &ALM_IFACE_EP(SYM),

void
ALM_IFACE_PROTO(ALM_IFACE_NAME)(void *arg)
{
    alm_ep_wrapper_t ALM_IFACE_CAT(g_entry_, ALM_IFACE_NAME) = {
       .g_ep = {
        /* e.g. ALM_IFACE_GET_VARIANTS -> ALM_IFACE_VARIANTS_ALL(ALM_IFACE_EP_VARIANT). */
        ALM_IFACE_GET_VARIANTS(ALM_IFACE_ID)(ALM_IFACE_EP_VARIANT)
        },
    };

    alm_iface_fixup(&ALM_IFACE_CAT(g_entry_, ALM_IFACE_NAME),
                    &ALM_IFACE_CAT(__arch_funcs_, ALM_IFACE_NAME));
}

#undef ALM_IFACE_EP_VARIANT
#undef ALM_IFACE_UARCHS_DEFAULT
#undef ALM_IFACE_UARCHS_ALL
#undef ALM_IFACE_UARCH
#undef ALM_IFACE_GET_UARCHS_I
#undef ALM_IFACE_GET_UARCHS
#undef ALM_IFACE_GET_VARIANTS_I
#undef ALM_IFACE_GET_VARIANTS
#undef ALM_IFACE_ID
#undef ALM_IFACE_ADAPT_DEFAULT
#undef ALM_IFACE_ADAPT_AVX512
#undef ALM_IFACE_ADAPT_ZEN
#undef ALM_IFACE_ADAPT_ZEN2
#undef ALM_IFACE_ADAPT_ZEN3
#undef ALM_IFACE_ADAPT_ZEN4
#undef ALM_IFACE_ADAPT_ZEN5
#undef ALM_IFACE_ADAPT_ZEN6
#undef ALM_IFACE_POL_REF
#undef ALM_IFACE_POL_WIDE
#undef ALM_IFACE_POL_ROW
#undef ALM_IFACE_EP
#undef ALM_IFACE_PROTO
#undef ALM_IFACE_VARIANTS_ARRAY
#undef ALM_IFACE_VARIANTS_SCALAR_REF
#undef ALM_IFACE_VARIANTS_SCALAR
#undef ALM_IFACE_VARIANTS_ALL
#undef ALM_IFACE
#undef ALM_IFACE_NAME
#undef ALM_IFACE_SP
#undef ALM_IFACE_DP
#undef ALM_IFACE_CAT
#undef ALM_IFACE_CAT_
