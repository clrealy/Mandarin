/* SPDX-License-Identifier: GPL-2.0-or-later */
#ifndef MANDARIN_AIR_MATRIX_H
#define MANDARIN_AIR_MATRIX_H
/* Compiler implementation only: AIR's SIMD-group matrix functions in NIR
 * subgroup operations. */
#include "air_call.h"

/* Whether `type` is a SIMD-group matrix, 64 floats, halves or bfloats, whose
 * value in NIR is the two of `bits` its lane holds. */
bool mandarin_air_matrix_type(LLVMTypeRef type, unsigned *bits);

/* Lowers a call of `callee`, named `name`, to *result, which stays NULL for
 * a store. */
enum mandarin_air_call_status mandarin_air_matrix_call(const struct mandarin_air_call_context *context,
                                                 LLVMValueRef call, LLVMValueRef callee,
                                                 const char *name, size_t name_bytes,
                                                 nir_def **result);
#endif
