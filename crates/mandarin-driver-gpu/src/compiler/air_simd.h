/* SPDX-License-Identifier: GPL-2.0-or-later */
#ifndef MANDARIN_AIR_SIMD_H
#define MANDARIN_AIR_SIMD_H
/* Compiler implementation only: AIR's SIMD-group and quad-group functions in
 * NIR subgroup operations. */
#include "air_call.h"

/* Lowers a call of `callee`, named `name`, to *result. */
enum mandarin_air_call_status mandarin_air_simd_call(const struct mandarin_air_call_context *context,
                                               LLVMValueRef call, LLVMValueRef callee,
                                               const char *name, size_t name_bytes,
                                               nir_def **result);
#endif
