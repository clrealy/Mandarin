/* SPDX-License-Identifier: GPL-2.0 */
#ifndef _ASM_MANDARIN_SET_MEMORY_H
#define _ASM_MANDARIN_SET_MEMORY_H
/* x86's asm/set_memory.h. Linux code under Mandarin edits no CPU page table, and
 * the units that include this call none of its functions, so it declares
 * none: a caller fails to compile rather than reach a page-table edit. */
#endif
