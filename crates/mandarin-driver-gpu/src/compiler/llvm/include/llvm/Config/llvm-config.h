/* SPDX-License-Identifier: GPL-2.0-or-later */
/*
 * The build configuration LLVM's C headers include. The AIR bridge calls the
 * C API of a shared LLVM 23 library and initializes no target, so it states
 * none of that library's configuration: C declarations
 * keep their default visibility, no native target is named and the target
 * lists beside this file are empty.
 */
#ifndef MANDARIN_LLVM_CONFIG_H
#define MANDARIN_LLVM_CONFIG_H
#endif
