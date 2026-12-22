/* SPDX-License-Identifier: GPL-2.0-or-later */
#ifndef MANDARIN_AIR_MATH_H
#define MANDARIN_AIR_MATH_H
/* Compiler implementation only: AIR's math, integer, conversion, derivative
 * and discard functions and LLVM's math intrinsics in NIR. */
#include "air_call.h"

/* Lowers a call of `callee`, named `name`. *result is the call's value, NULL
 * for void functions. */
enum mandarin_air_call_status mandarin_air_math_call(const struct mandarin_air_call_context *context,
                                               LLVMValueRef call, LLVMValueRef callee,
                                               const char *name, size_t name_bytes,
                                               nir_def **result);
#endif
