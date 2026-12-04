/* SPDX-License-Identifier: GPL-2.0-or-later */
#ifndef MANDARIN_STDBOOL_H
#define MANDARIN_STDBOOL_H
/* The <stdbool.h> Mandarin's own headers use in its Linux environment: Linux's
 * bool, false and true. */
#include <linux/stddef.h>
#include <linux/types.h>

#define __bool_true_false_are_defined 1
#endif
