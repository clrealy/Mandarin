/* SPDX-License-Identifier: GPL-2.0-or-later */
#ifndef MANDARIN_AIR_PRECISE_H
#define MANDARIN_AIR_PRECISE_H
/* Compiler implementation only: Metal's precise single-precision functions
 * and division in NIR. */
#include "compiler/nir/nir_builder.h"

/* A function of one lane. Those of one argument leave y unused. */
typedef nir_def *mandarin_air_precise_function(nir_builder *b, nir_def *x, nir_def *y);

/* `function` of each lane of x and y, of 32 bits, y possibly NULL. */
nir_def *mandarin_air_precise(nir_builder *b, mandarin_air_precise_function *function, nir_def *x,
                           nir_def *y);

mandarin_air_precise_function mandarin_air_precise_sin, mandarin_air_precise_cos, mandarin_air_precise_tan,
   mandarin_air_precise_sinpi, mandarin_air_precise_cospi, mandarin_air_precise_tanpi,
   mandarin_air_precise_asin, mandarin_air_precise_acos, mandarin_air_precise_atan,
   mandarin_air_precise_atan2, mandarin_air_precise_sinh, mandarin_air_precise_cosh,
   mandarin_air_precise_tanh, mandarin_air_precise_asinh, mandarin_air_precise_acosh,
   mandarin_air_precise_atanh, mandarin_air_precise_exp, mandarin_air_precise_exp2,
   mandarin_air_precise_exp10, mandarin_air_precise_log, mandarin_air_precise_log2,
   mandarin_air_precise_log10, mandarin_air_precise_pow, mandarin_air_precise_powr,
   mandarin_air_precise_sqrt, mandarin_air_precise_rsqrt, mandarin_air_precise_divide,
   mandarin_air_precise_fmod;

/* Functions of halves held in floats, in single precision, within Metal's
 * half bounds: x / y, x modulo y and the trigonometric functions. */
mandarin_air_precise_function mandarin_air_half_divide, mandarin_air_half_fmod, mandarin_air_half_sin,
   mandarin_air_half_cos, mandarin_air_half_tan, mandarin_air_half_sinpi, mandarin_air_half_cospi,
   mandarin_air_half_tanpi;

/* pow(x, y) from power, |x| to the y, as Metal's pow takes every other
 * operand: signs, zeros, infinities, NaNs, one and zero powers. */
nir_def *mandarin_air_pow_of(nir_builder *b, nir_def *x, nir_def *y, nir_def *power);
/* The length of x, or of x - y, as one lane. */
nir_def *mandarin_air_precise_length(nir_builder *b, nir_def *x, nir_def *y);
nir_def *mandarin_air_precise_normalize(nir_builder *b, nir_def *x);
#endif
