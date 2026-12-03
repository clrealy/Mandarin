/* SPDX-License-Identifier: GPL-2.0 */
#ifndef _ASM_MANDARIN_SMP_H
#define _ASM_MANDARIN_SMP_H
/* x86's asm/smp.h, of which units here use only this. Declaration only: it
 * writes back and invalidates every processor's caches, and Linux code runs
 * on one processor, so it needs the engine that owns the others. */
void wbinvd_on_all_cpus(void);
#endif
