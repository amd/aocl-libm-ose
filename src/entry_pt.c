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
 * OR PROFITS; OR BUSINESS INTERRUPT_PTRION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY,
 * WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
 * ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
 * POSSIBILITY OF SUCH DAMAGE.
 *
 */

#include <libm_macros.h>
#include <libm/amd_funcs_internal.h>
#include <libm/compiler.h>
#include <libm/iface.h>
#include <libm/entry_pt.h>
#include <libm/arch/all.h>   /* default-arch impls for non-NULL dispatch init */
#include "alm_arch.h"        /* alm_cpuid_init() - CPU detection */

#ifdef __cplusplus
extern "C"
{
#endif

#define ALM_EP_DEF(NAME, KIND) \
    alm_func_t G_ENTRY_PT_PTR(NAME) = (alm_func_t)&ALM_PROTO_##KIND(NAME);
ALM_ENTRY_PTS(ALM_EP_DEF)
#undef ALM_EP_DEF

#ifdef __cplusplus
}
#endif

static void CONSTRUCTOR
init_map_entry_points(void)
{
    /*
     * Detect the CPU microarchitecture BEFORE the dispatch fixup runs. Both
     * steps used to rely on separate __attribute__((constructor)) functions
     * whose relative order was decided by link order, so the fixup could run
     * before detection and leave dispatch stuck on the AVX2 default. Calling
     * detection explicitly here makes the ordering deterministic.
     */
    alm_cpuid_init();
    libm_iface_init();
}
