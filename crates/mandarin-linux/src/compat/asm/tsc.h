/* SPDX-License-Identifier: GPL-2.0 */
#ifndef _ASM_MANDARIN_TSC_H
#define _ASM_MANDARIN_TSC_H
/* The TSC's rate in kHz, as x86's asm/tsc.h exports it: the environment's
 * start sets it from its owner's calibrated rate. */
extern unsigned int tsc_khz;
#endif
