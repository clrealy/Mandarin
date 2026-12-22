/* SPDX-License-Identifier: GPL-2.0-or-later */
#ifndef _ASM_MANDARIN_CURRENT_H
#define _ASM_MANDARIN_CURRENT_H
#ifndef __ASSEMBLY__
struct task_struct;
struct task_struct *mandarin_linux_current(void);
#define get_current() mandarin_linux_current()
#define current get_current()
#endif
#endif
