/* SPDX-License-Identifier: GPL-2.0-or-later */
#ifndef MANDARIN_LEGACY_ELK_VALIDATE_H
#define MANDARIN_LEGACY_ELK_VALIDATE_H
#include <stdbool.h>
struct elk_compiler;
bool mandarin_legacy_elk_code_valid(const struct elk_compiler *, const void *, unsigned);
#endif
