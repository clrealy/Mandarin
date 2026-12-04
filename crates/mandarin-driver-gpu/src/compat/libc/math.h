/* SPDX-License-Identifier: GPL-2.0-or-later */
#ifndef MANDARIN_LIBC_MATH_H
#define MANDARIN_LIBC_MATH_H
#include <sys/cdefs.h>
__BEGIN_DECLS
#define M_E 2.7182818284590452354
#define M_LOG2E 1.4426950408889634074
#define M_LOG10E 0.43429448190325182765
#define M_LN2 0.69314718055994530942
#define M_LN10 2.30258509299404568402
#define M_PI 3.14159265358979323846
#define M_PI_2 1.57079632679489661923
#define M_PI_4 0.78539816339744830962
#define M_1_PI 0.31830988618379067154
#define M_2_PI 0.63661977236758134308
#define M_SQRT2 1.41421356237309504880
#define M_SQRT1_2 0.70710678118654752440
#define HUGE_VAL __builtin_huge_val()
#define HUGE_VALF __builtin_huge_valf()
#define INFINITY __builtin_inff()
#define NAN __builtin_nanf("")
#define FP_ILOGB0 (-2147483647 - 1)
#define FP_ILOGBNAN (-2147483647 - 1)
#define FP_NAN 0
#define FP_INFINITE 1
#define FP_ZERO 2
#define FP_SUBNORMAL 3
#define FP_NORMAL 4
#define isnan(x) __builtin_isnan(x)
#define isinf(x) __builtin_isinf(x)
#define isfinite(x) __builtin_isfinite(x)
#define isnormal(x) __builtin_isnormal(x)
#define signbit(x) __builtin_signbit(x)
#define fpclassify(x) \
	__builtin_fpclassify(FP_NAN, FP_INFINITE, FP_NORMAL, FP_SUBNORMAL, FP_ZERO, x)
#define MANDARIN_MATH_1(name) double name(double x); float name##f(float x);
#define MANDARIN_MATH_2(name) double name(double x, double y); float name##f(float x, float y);
MANDARIN_MATH_1(acos) MANDARIN_MATH_1(acosh) MANDARIN_MATH_1(asin) MANDARIN_MATH_1(asinh)
long double floorl(long double x);
MANDARIN_MATH_1(atan) MANDARIN_MATH_1(atanh) MANDARIN_MATH_1(cbrt) MANDARIN_MATH_1(ceil)
MANDARIN_MATH_1(cos) MANDARIN_MATH_1(cosh) MANDARIN_MATH_1(exp) MANDARIN_MATH_1(exp2)
MANDARIN_MATH_1(expm1) MANDARIN_MATH_1(fabs) MANDARIN_MATH_1(floor) MANDARIN_MATH_1(log)
MANDARIN_MATH_1(log10) MANDARIN_MATH_1(log1p) MANDARIN_MATH_1(log2) MANDARIN_MATH_1(nearbyint)
MANDARIN_MATH_1(rint) MANDARIN_MATH_1(round) MANDARIN_MATH_1(sin) MANDARIN_MATH_1(sinh)
MANDARIN_MATH_1(sqrt) MANDARIN_MATH_1(tan) MANDARIN_MATH_1(tanh) MANDARIN_MATH_1(trunc)
MANDARIN_MATH_2(atan2) MANDARIN_MATH_2(copysign) MANDARIN_MATH_2(fdim) MANDARIN_MATH_2(fmax)
MANDARIN_MATH_2(fmin) MANDARIN_MATH_2(fmod) MANDARIN_MATH_2(hypot) MANDARIN_MATH_2(nextafter)
MANDARIN_MATH_2(pow) MANDARIN_MATH_2(remainder)
#undef MANDARIN_MATH_1
#undef MANDARIN_MATH_2
double fma(double x, double y, double z);
float fmaf(float x, float y, float z);
double frexp(double x, int *exponent);
float frexpf(float x, int *exponent);
double ldexp(double x, int exponent);
double logb(double x);
double erf(double x);
float ldexpf(float x, int exponent);
double scalbn(double x, int exponent);
float scalbnf(float x, int exponent);
double modf(double x, double *integer);
float modff(float x, float *integer);
long lrint(double x);
long lrintf(float x);
long long llrint(double x);
long long llrintf(float x);
long lround(double x);
long lroundf(float x);
long long llround(double x);
long long llroundf(float x);
__END_DECLS
#endif
