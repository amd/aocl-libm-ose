/*
 * Copyright (C) 2026 Advanced Micro Devices, Inc. All rights reserved.
 *
 * C signatures for ALM_PROTOS. The including file sets
 * ALM_PROTO_NAME to ALM_PROTO_INTERNAL or FN_PROTOTYPE, and
 * ALM_PROTO_M512 to 1 to declare the vrs16 and vrd8 variants or 0 to omit them.
 */
#ifndef ALM_PROTO_EXPAND_H
#define ALM_PROTO_EXPAND_H

#define ALM_PROTO_CAT(a, b) ALM_PROTO_CAT_I(a, b)
#define ALM_PROTO_CAT_I(a, b) a##b
#define ALM_SP(n) ALM_PROTO_CAT(n, f)
#define ALM_VRS4(n) ALM_PROTO_CAT(ALM_PROTO_CAT(vrs4_, n), f)
#define ALM_VRS8(n) ALM_PROTO_CAT(ALM_PROTO_CAT(vrs8_, n), f)
#define ALM_VRS16(n) ALM_PROTO_CAT(ALM_PROTO_CAT(vrs16_, n), f)
#define ALM_VRD2(n) ALM_PROTO_CAT(vrd2_, n)
#define ALM_VRD4(n) ALM_PROTO_CAT(vrd4_, n)
#define ALM_VRD8(n) ALM_PROTO_CAT(vrd8_, n)
#define ALM_VRSA(n) ALM_PROTO_CAT(ALM_PROTO_CAT(vrsa_, n), f)
#define ALM_VRDA(n) ALM_PROTO_CAT(vrda_, n)

#define ALM_D_BINARY_SCAL_DP(sym) extern double ALM_PROTO_NAME(sym)(double, double);
#define ALM_D_BINARY_SCAL_SP(sym) extern float ALM_PROTO_NAME(sym)(float, float);
#define ALM_D_BINARY_VRD2(sym) extern __m128d ALM_PROTO_NAME(sym)(__m128d, __m128d);
#define ALM_D_BINARY_VRD4(sym) extern __m256d ALM_PROTO_NAME(sym)(__m256d, __m256d);
#define ALM_D_BINARY_VRDA(sym) extern void ALM_PROTO_NAME(sym)(int, const double *, const double *, double *);
#define ALM_D_BINARY_VRS4(sym) extern __m128 ALM_PROTO_NAME(sym)(__m128, __m128);
#define ALM_D_BINARY_VRS8(sym) extern __m256 ALM_PROTO_NAME(sym)(__m256, __m256);
#define ALM_D_BINARY_VRSA(sym) extern void ALM_PROTO_NAME(sym)(int, const float *, const float *, float *);
#define ALM_D_UNARY_SCAL_DP(sym) extern double ALM_PROTO_NAME(sym)(double);
#define ALM_D_UNARY_SCAL_SP(sym) extern float ALM_PROTO_NAME(sym)(float);
#define ALM_D_UNARY_VRD2(sym) extern __m128d ALM_PROTO_NAME(sym)(__m128d);
#define ALM_D_UNARY_VRD4(sym) extern __m256d ALM_PROTO_NAME(sym)(__m256d);
#define ALM_D_UNARY_VRDA(sym) extern void ALM_PROTO_NAME(sym)(int, const double *, double *);
#define ALM_D_UNARY_VRS4(sym) extern __m128 ALM_PROTO_NAME(sym)(__m128);
#define ALM_D_UNARY_VRS8(sym) extern __m256 ALM_PROTO_NAME(sym)(__m256);
#define ALM_D_UNARY_VRSA(sym) extern void ALM_PROTO_NAME(sym)(int, const float *, float *);
#define ALM_D_STRIDED_SP(sym) extern void ALM_PROTO_NAME(sym)(int, const float *, int, const float *, int, float *, int);
#define ALM_D_STRIDED_DP(sym) extern void ALM_PROTO_NAME(sym)(int, const double *, int, const double *, int, double *, int);

/* Templatized prototype generator presets. */
#define ALM_GROUP_ALL(sig, n) \
    ALM_D_##sig##_SCAL_SP(ALM_SP(n)) \
    ALM_D_##sig##_SCAL_DP(n) \
    ALM_D_##sig##_VRS4(ALM_VRS4(n)) \
    ALM_D_##sig##_VRS8(ALM_VRS8(n)) \
    ALM_D_##sig##_VRS16(ALM_VRS16(n)) \
    ALM_D_##sig##_VRD2(ALM_VRD2(n)) \
    ALM_D_##sig##_VRD4(ALM_VRD4(n)) \
    ALM_D_##sig##_VRD8(ALM_VRD8(n)) \
    ALM_D_##sig##_VRSA(ALM_VRSA(n)) \
    ALM_D_##sig##_VRDA(ALM_VRDA(n))

#define ALM_GROUP_SCALAR(sig, n) \
    ALM_D_##sig##_SCAL_SP(ALM_SP(n)) \
    ALM_D_##sig##_SCAL_DP(n)

#define ALM_GROUP_ARRAY(sig, n) \
    ALM_D_##sig##_VRSA(ALM_VRSA(n)) \
    ALM_D_##sig##_VRDA(ALM_VRDA(n))

#define ALM_GROUP_NAME(sig, n) ALM_D_##sig(n)

#define ALM_PROTO_FN(name, group, sig) ALM_GROUP_##group(sig, name)

/* Preset prototypes list: Unary, binary, strided . */
#define ALM_PROTOS(X) \
    /* Full unary */ \
    X(acos,                   ALL,       UNARY) \
    X(asin,                   ALL,       UNARY) \
    X(atan,                   ALL,       UNARY) \
    X(cos,                    ALL,       UNARY) \
    X(cosh,                   ALL,       UNARY) \
    X(erf,                    ALL,       UNARY) \
    X(erfc,                   ALL,       UNARY) \
    X(exp,                    ALL,       UNARY) \
    X(exp10,                  ALL,       UNARY) \
    X(exp2,                   ALL,       UNARY) \
    X(fabs,                   ALL,       UNARY) \
    X(log,                    ALL,       UNARY) \
    X(log2,                   ALL,       UNARY) \
    X(round,                  ALL,       UNARY) \
    X(sin,                    ALL,       UNARY) \
    X(sqrt,                   ALL,       UNARY) \
    X(tan,                    ALL,       UNARY) \
    X(tanh,                   ALL,       UNARY) \
    /* Scalar unary */ \
    X(acosh,                  SCALAR,    UNARY) \
    X(asinh,                  SCALAR,    UNARY) \
    X(atanh,                  SCALAR,    UNARY) \
    X(ceil,                   SCALAR,    UNARY) \
    X(cospi,                  SCALAR,    UNARY) \
    X(floor,                  SCALAR,    UNARY) \
    X(logb,                   SCALAR,    UNARY) \
    X(nearbyint,              SCALAR,    UNARY) \
    X(rint,                   SCALAR,    UNARY) \
    X(sinh,                   SCALAR,    UNARY) \
    X(sinpi,                  SCALAR,    UNARY) \
    X(tanpi,                  SCALAR,    UNARY) \
    X(trunc,                  SCALAR,    UNARY) \
    /* Scalar binary */ \
    X(copysign,               SCALAR,    BINARY) \
    X(fdim,                   SCALAR,    BINARY) \
    X(fmod,                   SCALAR,    BINARY) \
    X(hypot,                  SCALAR,    BINARY) \
    X(nextafter,              SCALAR,    BINARY) \
    X(remainder,              SCALAR,    BINARY) \
    /* Full binary */ \
    X(pow,                    ALL,       BINARY) \
    /* Array binary */ \
    X(add,                    ARRAY,     BINARY) \
    X(div,                    ARRAY,     BINARY) \
    X(mul,                    ARRAY,     BINARY) \
    X(sub,                    ARRAY,     BINARY) \
    /* Strided array. Float name is <func>fi. */ \
    X(vrsa_addfi,             NAME,      STRIDED_SP) \
    X(vrda_addi,              NAME,      STRIDED_DP) \
    X(vrsa_subfi,             NAME,      STRIDED_SP) \
    X(vrda_subi,              NAME,      STRIDED_DP) \
    X(vrsa_mulfi,             NAME,      STRIDED_SP) \
    X(vrda_muli,              NAME,      STRIDED_DP) \
    X(vrsa_divfi,             NAME,      STRIDED_SP) \
    X(vrda_divi,              NAME,      STRIDED_DP) \
    X(vrsa_fmaxfi,            NAME,      STRIDED_SP) \
    X(vrda_fmaxi,             NAME,      STRIDED_DP) \
    X(vrsa_fminfi,            NAME,      STRIDED_SP) \
    X(vrda_fmini,             NAME,      STRIDED_DP)

#endif /* ALM_PROTO_EXPAND_H */

#ifndef ALM_PROTO_M512
#error "Define ALM_PROTO_M512 to 0 or 1 before including <libm/alm_proto.h>"
#endif

/* Redefined on each include so they follow this include's ALM_PROTO_M512. */
#undef ALM_D_BINARY_VRD8
#undef ALM_D_BINARY_VRS16
#undef ALM_D_UNARY_VRD8
#undef ALM_D_UNARY_VRS16
#if ALM_PROTO_M512
#define ALM_D_BINARY_VRD8(sym) extern __m512d ALM_PROTO_NAME(sym)(__m512d, __m512d);
#define ALM_D_BINARY_VRS16(sym) extern __m512 ALM_PROTO_NAME(sym)(__m512, __m512);
#define ALM_D_UNARY_VRD8(sym) extern __m512d ALM_PROTO_NAME(sym)(__m512d);
#define ALM_D_UNARY_VRS16(sym) extern __m512 ALM_PROTO_NAME(sym)(__m512);
#else
#define ALM_D_BINARY_VRD8(sym)
#define ALM_D_BINARY_VRS16(sym)
#define ALM_D_UNARY_VRD8(sym)
#define ALM_D_UNARY_VRS16(sym)
#endif

/* Protoptypes for functions with custom signatures / variant support. */
extern float ALM_PROTO_NAME(atan2f)(float x, float y);
extern double ALM_PROTO_NAME(atan2)(double x, double y);
extern __m128d ALM_PROTO_NAME(vrd2_atan2)(__m128d y, __m128d x);
extern __m256d ALM_PROTO_NAME(vrd4_atan2)(__m256d y, __m256d x);
#if ALM_PROTO_M512
extern __m512d ALM_PROTO_NAME(vrd8_atan2)(__m512d y, __m512d x);
#endif

extern double ALM_PROTO_NAME(cdfnorm)(double x);
extern __m128d ALM_PROTO_NAME(vrd2_cdfnorm)(__m128d x);
extern __m256d ALM_PROTO_NAME(vrd4_cdfnorm)(__m256d x);
extern void ALM_PROTO_NAME(vrda_cdfnorm)(int n, const double *x, double *y);
#if ALM_PROTO_M512
extern __m512d ALM_PROTO_NAME(vrd8_cdfnorm)(__m512d x);
#endif

extern double ALM_PROTO_NAME(cdfnorminv)(double x);
extern __m128d ALM_PROTO_NAME(vrd2_cdfnorminv)(__m128d x);
extern __m256d ALM_PROTO_NAME(vrd4_cdfnorminv)(__m256d x);
extern void ALM_PROTO_NAME(vrda_cdfnorminv)(int n, const double *x, double *y);
#if ALM_PROTO_M512
extern __m512d ALM_PROTO_NAME(vrd8_cdfnorminv)(__m512d x);
#endif

extern double ALM_PROTO_NAME(erfcinv)(double x);
extern __m128d ALM_PROTO_NAME(vrd2_erfcinv)(__m128d x);
extern __m256d ALM_PROTO_NAME(vrd4_erfcinv)(__m256d x);
extern void ALM_PROTO_NAME(vrda_erfcinv)(int n, const double *x, double *y);
#if ALM_PROTO_M512
extern __m512d ALM_PROTO_NAME(vrd8_erfcinv)(__m512d x);
#endif

extern double ALM_PROTO_NAME(erfinv)(double x);
extern __m128d ALM_PROTO_NAME(vrd2_erfinv)(__m128d x);
extern __m256d ALM_PROTO_NAME(vrd4_erfinv)(__m256d x);
extern void ALM_PROTO_NAME(vrda_erfinv)(int n, const double *x, double *y);
#if ALM_PROTO_M512
extern __m512d ALM_PROTO_NAME(vrd8_erfinv)(__m512d x);
#endif

extern float ALM_PROTO_NAME(cbrtf)(float x);
extern double ALM_PROTO_NAME(cbrt)(double x);
extern __m128 ALM_PROTO_NAME(vrs4_cbrtf)(__m128 x);
extern __m256 ALM_PROTO_NAME(vrs8_cbrtf)(__m256 x);
extern __m128d ALM_PROTO_NAME(vrd2_cbrt)(__m128d x);
extern void ALM_PROTO_NAME(vrsa_cbrtf)(int len, const float *src, float *dst);
extern void ALM_PROTO_NAME(vrda_cbrt)(int len, const double *src, double *dst);

extern float ALM_PROTO_NAME(expm1f)(float x);
extern double ALM_PROTO_NAME(expm1)(double x);
extern __m128 ALM_PROTO_NAME(vrs4_expm1f)(__m128 x);
extern __m128d ALM_PROTO_NAME(vrd2_expm1)(__m128d x);
extern __m256d ALM_PROTO_NAME(vrd4_expm1)(__m256d x);
extern void ALM_PROTO_NAME(vrsa_expm1f)(int n, const float *x, float *y);
extern void ALM_PROTO_NAME(vrda_expm1)(int n, const double *x, double *y);

extern float ALM_PROTO_NAME(log10f)(float x);
extern double ALM_PROTO_NAME(log10)(double x);
extern __m128 ALM_PROTO_NAME(vrs4_log10f)(__m128 x);
extern __m256 ALM_PROTO_NAME(vrs8_log10f)(__m256 x);
extern __m128d ALM_PROTO_NAME(vrd2_log10)(__m128d x);
extern void ALM_PROTO_NAME(vrsa_log10f)(int n, const float *src, float *dst);
extern void ALM_PROTO_NAME(vrda_log10)(int n, const double *src, double *dst);
#if ALM_PROTO_M512
extern __m512 ALM_PROTO_NAME(vrs16_log10f)(__m512 x);
#endif

extern float ALM_PROTO_NAME(log1pf)(float x);
extern double ALM_PROTO_NAME(log1p)(double x);
extern __m128 ALM_PROTO_NAME(vrs4_log1pf)(__m128 x);
extern __m128d ALM_PROTO_NAME(vrd2_log1p)(__m128d x);
extern void ALM_PROTO_NAME(vrsa_log1pf)(int n, const float *src, float *dst);
extern void ALM_PROTO_NAME(vrda_log1p)(int n, const double *src, double *dst);

extern float ALM_PROTO_NAME(fmaxf)(float x, float y);
extern double ALM_PROTO_NAME(fmax)(double x, double y);
extern void ALM_PROTO_NAME(vrsa_fmaxf)(int len, const float *lhs, const float *rhs, float *dst);
extern void ALM_PROTO_NAME(vrda_fmax)(int len, const double *lhs, const double *rhs, double *dst);

extern float ALM_PROTO_NAME(fminf)(float x, float y);
extern double ALM_PROTO_NAME(fmin)(double x, double y);
extern void ALM_PROTO_NAME(vrsa_fminf)(int len, const float *lhs, const float *rhs, float *dst);
extern void ALM_PROTO_NAME(vrda_fmin)(int len, const double *lhs, const double *rhs, double *dst);

extern double ALM_PROTO_NAME(fma)(double x, double y, double z);
extern float ALM_PROTO_NAME(fmaf)(float x, float y, float z);
extern double ALM_PROTO_NAME(frexp)(double value, int *exp);
extern float ALM_PROTO_NAME(frexpf)(float value, int *exp);
extern double ALM_PROTO_NAME(ldexp)(double x, int exp);
extern float ALM_PROTO_NAME(ldexpf)(float x, int exp);
extern double ALM_PROTO_NAME(scalbn)(double x, int n);
extern float ALM_PROTO_NAME(scalbnf)(float x, int n);
extern double ALM_PROTO_NAME(scalbln)(double x, long int n);
extern float ALM_PROTO_NAME(scalblnf)(float x, long int n);
extern double ALM_PROTO_NAME(modf)(double x, double *iptr);
extern float ALM_PROTO_NAME(modff)(float x, float *iptr);
extern double ALM_PROTO_NAME(nan)(const char *tagp);
extern float ALM_PROTO_NAME(nanf)(const char *tagp);
extern double ALM_PROTO_NAME(nexttoward)(double x, long double y);
extern float ALM_PROTO_NAME(nexttowardf)(float x, long double y);
extern double ALM_PROTO_NAME(remquo)(double x, double y, int *quo);
extern float ALM_PROTO_NAME(remquof)(float x, float y, int *quo);
extern int ALM_PROTO_NAME(finite)(double x);
extern int ALM_PROTO_NAME(finitef)(float x);
extern int ALM_PROTO_NAME(ilogb)(double x);
extern int ALM_PROTO_NAME(ilogbf)(float x);
extern long int ALM_PROTO_NAME(lrint)(double x);
extern long int ALM_PROTO_NAME(lrintf)(float x);
extern long int ALM_PROTO_NAME(lround)(double d);
extern long int ALM_PROTO_NAME(lroundf)(float f);
extern long long int ALM_PROTO_NAME(llrint)(double x);
extern long long int ALM_PROTO_NAME(llrintf)(float x);
extern long long int ALM_PROTO_NAME(llround)(double d);
extern long long int ALM_PROTO_NAME(llroundf)(float f);
extern fc64_t ALM_PROTO_NAME(cexp)(fc64_t f);
extern fc32_t ALM_PROTO_NAME(cexpf)(fc32_t f);
extern fc64_t ALM_PROTO_NAME(clog)(fc64_t f);
extern fc32_t ALM_PROTO_NAME(clogf)(fc32_t f);
extern fc64_t ALM_PROTO_NAME(cpow)(fc64_t x, fc64_t y);
extern fc32_t ALM_PROTO_NAME(cpowf)(fc32_t x, fc32_t y);

extern __m128 ALM_PROTO_NAME(vrs4_powxf)(__m128 x, float y);
extern __m256 ALM_PROTO_NAME(vrs8_powxf)(__m256 x, float y);
extern __m128d ALM_PROTO_NAME(vrd2_powx)(__m128d x, double y);
extern __m256d ALM_PROTO_NAME(vrd4_powx)(__m256d x, double y);
extern void ALM_PROTO_NAME(vrsa_powxf)(int n, const float *s1, float s2, float *d);
extern void ALM_PROTO_NAME(vrda_powx)(int n, const double *s1, double s2, double *d);
#if ALM_PROTO_M512
extern __m512 ALM_PROTO_NAME(vrs16_powxf)(__m512 x, float y);
extern __m512d ALM_PROTO_NAME(vrd8_powx)(__m512d x, double y);
#endif

extern __m128 ALM_PROTO_NAME(vrs4_linearfracf)(__m128 x, __m128 y, float sca, float sha, float scb, float shb);
extern __m256 ALM_PROTO_NAME(vrs8_linearfracf)(__m256 x, __m256 y, float sca, float sha, float scb, float shb);
extern __m128d ALM_PROTO_NAME(vrd2_linearfrac)(__m128d x, __m128d y, double sca, double sha, double scb, double shb);
extern __m256d ALM_PROTO_NAME(vrd4_linearfrac)(__m256d x, __m256d y, double sca, double sha, double scb, double shb);
extern void ALM_PROTO_NAME(vrsa_linearfracf)(int len, const float *x, const float *y, float scx, float shx, float scy, float shy, float *result);
extern void ALM_PROTO_NAME(vrda_linearfrac)(int len, const double *x, const double *y, double scx, double shx, double scy, double shy, double *result);
#if ALM_PROTO_M512
extern __m512 ALM_PROTO_NAME(vrs16_linearfracf)(__m512 x, __m512 y, float sca, float sha, float scb, float shb);
extern __m512d ALM_PROTO_NAME(vrd8_linearfrac)(__m512d x, __m512d y, double sca, double sha, double scb, double shb);
#endif

extern void ALM_PROTO_NAME(sincos)(double x, double *s, double *c);
extern void ALM_PROTO_NAME(sincosf)(float x, float *s, float *c);
extern void ALM_PROTO_NAME(vrs4_sincosf)(__m128 x, __m128 *sin, __m128 *cos);
extern void ALM_PROTO_NAME(vrs8_sincosf)(__m256 x, __m256 *sin, __m256 *cos);
extern void ALM_PROTO_NAME(vrd2_sincos)(__m128d x, __m128d *ys, __m128d *yc);
extern void ALM_PROTO_NAME(vrd4_sincos)(__m256d x, __m256d *s, __m256d *c);
extern void ALM_PROTO_NAME(vrda_sincos)(int n, const double *x, double *ys, double *yc);
extern void ALM_PROTO_NAME(vrsa_sincosf)(int n, const float *x, float *ys, float *yc);
#if ALM_PROTO_M512
extern void ALM_PROTO_NAME(vrs16_sincosf)(__m512 x, __m512 *sin, __m512 *cos);
extern void ALM_PROTO_NAME(vrd8_sincos)(__m512d x, __m512d *s, __m512d *c);
#endif

/* Stable Sort (Keep this section isolated from other libm content) */
extern int ALM_PROTO_NAME(stablesort_getsize_64f)(int len, int *workspace_size);
extern int ALM_PROTO_NAME(stablesort_ascend_64f)(const double *src, int src_stride_bytes, int *dst_index, int len, void *workspace);
