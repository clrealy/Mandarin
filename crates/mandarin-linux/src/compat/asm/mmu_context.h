/* SPDX-License-Identifier: GPL-2.0-only */
#ifndef ASM_MANDARIN_MMU_CONTEXT_H
#define ASM_MANDARIN_MMU_CONTEXT_H

/* What the generic half below uses, as x86's asm/mmu_context.h has it through
 * its own includes: bool, and current for activate_mm(). A unit may include
 * linux/mmu_context.h first (i915's userptr does). */
#include <linux/types.h>
#include <asm/current.h>

struct mm_struct;
struct task_struct;

/* The original x86 interface. Native address-space switching requires its
 * owning root provider; a declaration does not supply a no-op switch. */
extern void switch_mm(struct mm_struct *prev, struct mm_struct *next,
		      struct task_struct *tsk);

#include <asm-generic/mmu_context.h>

#endif
