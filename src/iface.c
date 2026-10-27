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

#include <stddef.h>                     /* for NULL */

/*
 * CPU detection via internal utils module (alm_arch.h)
 * Provides alm_cpuid_* functions for architecture and feature detection.
 */
#include "alm_arch.h"

#include <libm/entry_pt.h>
#include <libm/iface.h>


struct entry_pt_interface entry_pt_initializers[C_AMD_LAST_ENTRY] = {
#define ALM_IFACE_INIT(ENUM, NAME) \
    [C_AMD_##ENUM] = {LIBM_IFACE_PROTO(NAME), NULL},
    ALM_IFACE_ENTRIES(ALM_IFACE_INIT)
#undef ALM_IFACE_INIT
};

#ifndef ARRAY_SIZE
#define ARRAY_SIZE(x) (sizeof(x) / sizeof((x)[0]))
#endif

void
libm_iface_init(void)
{
    int n = ARRAY_SIZE(entry_pt_initializers);
    struct entry_pt_interface *ptr;

    for (int i = 0; i < n; i++) {
        ptr = &entry_pt_initializers[i];
        if (ptr && ptr->epi_init) {
            ptr->epi_init(ptr->epi_arg);
        }
    }
}


static alm_func_t
alm_iface_fixup_one(const struct alm_arch_funcs *alm_funcs,
                    alm_uarch_ver_t arch_ver, int idx)
{
    alm_func_t ret = (alm_func_t)NULL;

    if (!alm_funcs)
        return  ret;

    /* if invalid arg, fixup with defaults */
    if (ALM_UARCH_MAX - arch_ver >=
        ALM_UARCH_MAX - ALM_UARCH_VER_DEFAULT)
        arch_ver = alm_funcs->def_arch;

    /* if corrupted arch_version */
    if (ALM_UARCH_MAX - arch_ver >=
        ALM_UARCH_MAX - ALM_UARCH_VER_DEFAULT)
        arch_ver = ALM_UARCH_VER_DEFAULT;

    for (int i = arch_ver; i >=0 ; i--) {
        /* Keep searching till we find default version */
        if (alm_funcs->funcs[i][idx]) {
            ret = alm_funcs->funcs[i][idx];
            break;
        }
    }

    /* or NULL */
    return ret;
}

#ifdef ALM_STATIC_DISPATCH
/* The below code is for static dispatch, set during cmake configure */
static alm_uarch_ver_t
alm_get_uach(void)
{
#if (ALM_STATIC_DISPATCH==AVX2) || (ALM_STATIC_DISPATCH==ZEN2)
    return ALM_UARCH_VER_ZEN2;
#elif ALM_STATIC_DISPATCH==AVX512  /* Select AVX512 ISA Path */
    return ALM_UARCH_VER_AVX512;
#elif ALM_STATIC_DISPATCH==ZEN3
    return ALM_UARCH_VER_ZEN3;
#elif ALM_STATIC_DISPATCH==ZEN4
    return ALM_UARCH_VER_ZEN4;
#elif ALM_STATIC_DISPATCH==ZEN5
    return ALM_UARCH_VER_ZEN5;
#elif ALM_STATIC_DISPATCH==ZEN6
    return ALM_UARCH_VER_ZEN6;
#else
    printf("Please set ALM_STATIC_DISPATCH to one of AVX2, ZEN2, ZEN3, ZEN4, ZEN5, ZEN6, AVX512 \n");
#endif
}
#else
static alm_uarch_ver_t
alm_get_uach(void)
{
    alm_uarch_ver_t arch_ver;

    if (alm_cpuid_arch_is_zen6(ALM_CURRENT_CPU_NUM))
    {
        const char* const flags_array[] = {"avx512f"};

        if (alm_cpuid_has_flags(ALM_CURRENT_CPU_NUM, flags_array, 1))
            arch_ver = ALM_UARCH_VER_ZEN6;
        else
            arch_ver = ALM_UARCH_VER_ZEN3;

    }
    else if (alm_cpuid_arch_is_zen5(ALM_CURRENT_CPU_NUM))
    {
        const char* const flags_array[] = {"avx512f"};

        if (alm_cpuid_has_flags(ALM_CURRENT_CPU_NUM, flags_array, 1))
            arch_ver = ALM_UARCH_VER_ZEN5;
        else
            arch_ver = ALM_UARCH_VER_ZEN3;

    }
    else if (alm_cpuid_arch_is_zen4(ALM_CURRENT_CPU_NUM))
    {
        const char* const flags_array[] = {"avx512f"};

        if (alm_cpuid_has_flags(ALM_CURRENT_CPU_NUM, flags_array, 1))
            arch_ver = ALM_UARCH_VER_ZEN4;
        else
            arch_ver = ALM_UARCH_VER_ZEN3;

    }
    else if (alm_cpuid_arch_is_zen3(ALM_CURRENT_CPU_NUM))
        arch_ver = ALM_UARCH_VER_ZEN3;
    else if (alm_cpuid_arch_is_zen2(ALM_CURRENT_CPU_NUM))
        arch_ver = ALM_UARCH_VER_ZEN2;
    else if (alm_cpuid_arch_is_zen(ALM_CURRENT_CPU_NUM))
        arch_ver = ALM_UARCH_VER_ZEN;
    else
    {
        /* Select deafult (AVX2 ISA) code-path */
        arch_ver = ALM_UARCH_VER_DEFAULT;

        /* Select AVX512 ISA code-path.
         * Kernels are built with -mavx512f -mavx512dq -mavx512vl, so all
         * three must be present or those instructions will fault. */
        const char* const flags_array[] = {"avx512f", "avx512dq", "avx512vl"};
        if (alm_cpuid_has_flags(ALM_CURRENT_CPU_NUM, flags_array, 3))
            arch_ver = ALM_UARCH_VER_AVX512;
    }
    return arch_ver;
}
#endif

void
alm_iface_fixup(alm_ep_wrapper_t *g_ep_wrapper,
                const struct alm_arch_funcs *alm_funcs)
{
    static alm_uarch_ver_t arch_ver;

    if (!alm_funcs)
        return;

    arch_ver = alm_get_uach();

    for (int i = ((int)ALM_FUNC_VAR_MAX-1); i >=0 ; i--) {
        alm_ep_func_t *gptr = g_ep_wrapper->g_ep[i];

        if (gptr) {
            /* Overwrite only if find valid function */
            alm_ep_func_t f = alm_iface_fixup_one(alm_funcs, arch_ver, i);
            if (f)
                *gptr = f;
        }
    }
}
