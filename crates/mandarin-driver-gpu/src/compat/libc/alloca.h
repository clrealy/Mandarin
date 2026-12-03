/* SPDX-License-Identifier: GPL-2.0-or-later */
#ifndef MANDARIN_LIBC_ALLOCA_H
#define MANDARIN_LIBC_ALLOCA_H
#define alloca(size) __builtin_alloca(size)
#endif
