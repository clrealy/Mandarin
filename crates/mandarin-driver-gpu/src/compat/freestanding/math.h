/* SPDX-License-Identifier: GPL-2.0-or-later */
/* The functions Mesa's floating-point helpers name; see assert.h. The integer
 * encoders call none of them, and nothing defines them.
 */
#ifndef MANDARIN_FREESTANDING_MATH_H
#define MANDARIN_FREESTANDING_MATH_H
float fabsf(float);
double fmax(double, double);
double fmin(double, double);
long long llroundf(float);
long lrintf(float);
float roundf(float);
#endif
