/* SPDX-License-Identifier: GPL-2.0 */
#ifndef _ASM_MANDARIN_CPUFEATURE_H
#define _ASM_MANDARIN_CPUFEATURE_H
/* x86's CPU feature queries (asm/cpufeature.h), answered from CPUID on the
 * processor Linux code runs on: no feature array is kept or fabricated. Only
 * the features a unit here asks about are named, with x86's numbers
 * (asm/cpufeatures.h: word * 32 + bit), so asking about another fails to
 * compile rather than being answered for. */
#include <linux/types.h>

/* CPUID.01H:EDX, x86's word 0. */
#define X86_FEATURE_CLFLUSH	(0 * 32 + 19)
/* CPUID.01H:ECX, x86's word 4. */
#define X86_FEATURE_XMM4_1	(4 * 32 + 19)
#define X86_FEATURE_HYPERVISOR	(4 * 32 + 31)

bool mandarin_linux_cpu_has(unsigned int feature);
#define boot_cpu_has(feature)	mandarin_linux_cpu_has(feature)
#define static_cpu_has(feature)	mandarin_linux_cpu_has(feature)

/* The CLFLUSH line, in bytes, CPUID.01H:EBX[15:8] gives. */
unsigned int mandarin_linux_clflush_bytes(void);
#endif
