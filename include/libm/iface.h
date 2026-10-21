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

#ifndef __AMD_LIBM_IFACE_H__
#define __AMD_LIBM_IFACE_H__


#if defined(__cplusplus)
extern "C" {
#endif


/*
 * Auto generate C_AMD_* enum, and entry_pt_initializers[] and 
 * extern declarations from this list.
 * Index 0 is unused, so the first name is 1.
 */
#define ALM_IFACE_ENTRIES(X) \
    X(ACOS,                   acos) \
    X(ACOSH,                  acosh) \
    X(ASIN,                   asin) \
    X(ASINH,                  asinh) \
    X(ATAN2,                  atan2) \
    X(ATAN,                   atan) \
    X(ATANH,                  atanh) \
    X(CBRT,                   cbrt) \
    X(CEIL,                   ceil) \
    X(COPYSIGN,               copysign) \
    X(COS,                    cos) \
    X(COSH,                   cosh) \
    X(COSPI,                  cospi) \
    X(EXP10,                  exp10) \
    X(EXP2,                   exp2) \
    X(EXP,                    exp) \
    X(EXPM1,                  expm1) \
    X(FABS,                   fabs) \
    X(FDIM,                   fdim) \
    X(FLOOR,                  floor) \
    X(FMA,                    fma) \
    X(FMAX,                   fmax) \
    X(FMIN,                   fmin) \
    X(FMOD,                   fmod) \
    X(FREXP,                  frexp) \
    X(HYPOT,                  hypot) \
    X(LDEXP,                  ldexp) \
    X(LOG10,                  log10) \
    X(LOG1P,                  log1p) \
    X(LOG2,                   log2) \
    X(LOGB,                   logb) \
    X(LOG,                    log) \
    X(MODF,                   modf) \
    X(NAN,                    nan) \
    X(NEARBYINT,              nearbyint) \
    X(NEXTAFTER,              nextafter) \
    X(NEXTTOWARD,             nexttoward) \
    X(POW,                    pow) \
    X(POWX,                   powx) \
    X(REMAINDER,              remainder) \
    X(REMQUO,                 remquo) \
    X(RINT,                   rint) \
    X(ROUND,                  round) \
    X(SCALBLN,                scalbln) \
    X(SCALBN,                 scalbn) \
    X(SIN,                    sin) \
    X(SINH,                   sinh) \
    X(SINPI,                  sinpi) \
    X(SQRT,                   sqrt) \
    X(TAN,                    tan) \
    X(TANH,                   tanh) \
    X(TANPI,                  tanpi) \
    X(TRUNC,                  trunc) \
    X(ERF,                    erf) \
    X(ERFC,                   erfc) \
    X(ERFINV,                 erfinv) \
    X(ERFCINV,                erfcinv) \
    X(SINCOS,                 sincos) \
    X(ADD,                    add) \
    X(SUB,                    sub) \
    X(MUL,                    mul) \
    X(DIV,                    div) \
    X(ADDI,                   addi) \
    X(SUBI,                   subi) \
    X(MULI,                   muli) \
    X(DIVI,                   divi) \
    X(FMAXI,                  fmaxi) \
    X(FMINI,                  fmini) \
    X(LINEARFRAC,             linearfrac) \
    X(CDFNORM,                cdfnorm) \
    X(CDFNORMINV,             cdfnorminv) \
    /* Integer variants */ \
    X(FINITE,                 finite) \
    X(ILOGB,                  ilogb) \
    X(LRINT,                  lrint) \
    X(LROUND,                 lround) \
    X(LLRINT,                 llrint) \
    X(LLROUND,                llround) \
    /* complex */ \
    X(CEXP,                   cexp) \
    X(CPOW,                   cpow) \
    X(CLOG,                   clog) \
    /* Stable Sort (Keep this section isolated from other libm content) */ \
    X(STABLESORT_GETSIZE_64F, stablesort_getsize_64f) \
    X(STABLESORT_ASCEND_64F,  stablesort_ascend_64f)

enum {
    /* We leave '0', */
#define ALM_IFACE_ENUM(ENUM, NAME) C_AMD_##ENUM,
    C_AMD_NONE = 0,
    ALM_IFACE_ENTRIES(ALM_IFACE_ENUM)
#undef ALM_IFACE_ENUM
    /*
     * This one needs to be last one, REALLY !!!
     */
    C_AMD_LAST_ENTRY,
};

#if defined(__cplusplus)
}
#endif

#define LIBM_IFACE_PROTO(fn) libm_iface_amd_##fn

/* INIT function for libm */
extern void libm_iface_init(void);

/* function specific initializer */
#define ALM_IFACE_EXTERN(ENUM, NAME) extern void LIBM_IFACE_PROTO(NAME)(void *arg);
ALM_IFACE_ENTRIES(ALM_IFACE_EXTERN)
#undef ALM_IFACE_EXTERN

struct entry_pt_interface {
    void (*epi_init)(void *arg);
    void *epi_arg;
};

extern struct entry_pt_interface entry_pt_initializers[C_AMD_LAST_ENTRY];

/*
 * NOTE: The offsets to be maintained in src/iface/ *.c files
 *       will break otherwise
 */
enum ALM_FUNC_VARIANTS {
    ALM_FUNC_SCAL_SP,
    ALM_FUNC_SCAL_DP,
    ALM_FUNC_VECT_SP_4,  /* Single Precision */
    ALM_FUNC_VECT_SP_8,
    ALM_FUNC_VECT_DP_2,  /* Double precision */
    ALM_FUNC_VECT_DP_4,

    /*vector array variants*/
    ALM_FUNC_VECT_SP_ARR,
    ALM_FUNC_VECT_DP_ARR,

    ALM_FUNC_SCAL_HP,
    ALM_FUNC_VECT_HP_8,  /* Half Precision */
    ALM_FUNC_VECT_HP_16,
    ALM_FUNC_VECT_HP_32,

    ALM_FUNC_VECT_SP_16,
    ALM_FUNC_VECT_DP_8,

    ALM_FUNC_SCAL_SP_CMPLX, /* Complex variant */
    ALM_FUNC_SCAL_DP_CMPLX,

    ALM_FUNC_VAR_MAX,                   /* should be last, always */
};
typedef enum ALM_FUNC_VARIANTS alm_func_var_t;

enum ALM_UARCH_VERSIONS {
    ALM_UARCH_VER_DEFAULT,
    ALM_UARCH_VER_BASE64,
    ALM_UARCH_VER_FMA3,
    ALM_UARCH_VER_AVX512,
    ALM_UARCH_VER_ZEN,
    ALM_UARCH_VER_ZENPLUS = ALM_UARCH_VER_ZEN,
    ALM_UARCH_VER_ZEN2,
    ALM_UARCH_VER_ZEN3,
    ALM_UARCH_VER_ZEN4,
    ALM_UARCH_VER_ZEN5,
    ALM_UARCH_VER_ZEN6,

    ALM_UARCH_MAX,                       /* should be last, always */
};
typedef enum ALM_UARCH_VERSIONS alm_uarch_ver_t;

#ifndef alm_func_t
typedef void (*alm_func_t)(void);
#endif

struct alm_ep_wrapper {
    alm_func_t * g_ep[ALM_FUNC_VAR_MAX];
};
typedef struct alm_ep_wrapper alm_ep_wrapper_t;

struct alm_arch_funcs {
    alm_uarch_ver_t  def_arch;          /* Default version to choose */
    void *           funcs[ALM_UARCH_MAX][ALM_FUNC_VAR_MAX]; /* function array */
};

void alm_iface_fixup(alm_ep_wrapper_t *g_ep_wrapper,
                     const struct alm_arch_funcs *alm_funcs);

#endif  /* __AMD_LIBM_IFACE_H__ */
