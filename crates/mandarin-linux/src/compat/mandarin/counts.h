/* SPDX-License-Identifier: GPL-2.0-or-later */
#ifndef MANDARIN_COUNTS_H
#define MANDARIN_COUNTS_H
#include <linux/types.h>

struct task_struct;

/* Slots per kind. A slot keeps the function that first claimed it; calls of
 * functions past the last slot count in `other`. Function 1 stands for none. */
#define MANDARIN_LINUX_COUNT_SLOTS 32

struct mandarin_linux_count {
	unsigned long function;
	unsigned long count;
};

struct mandarin_linux_count_kind {
	struct mandarin_linux_count slots[MANDARIN_LINUX_COUNT_SLOTS];
	unsigned long other;
};

/* What ran in the environment, for the host's heartbeat, which reads and
 * clears the counts. Updated with atomics only; nothing here reads them. */
struct mandarin_linux_counts {
	/* Timer-list and high-resolution timer callbacks, by function. */
	struct mandarin_linux_count_kind timers;
	/* Work items, by function. */
	struct mandarin_linux_count_kind works;
	/* Tasks a timeout woke, by the work item or thread function the task
	 * was running (zero for neither). */
	struct mandarin_linux_count_kind sleepers;
	/* Tasks a timeout woke. */
	unsigned long timeouts;
};

extern struct mandarin_linux_counts mandarin_linux_counts;

void mandarin_linux_count(struct mandarin_linux_count_kind *kind, unsigned long function);
/* Count a timeout's wake of `task`; `woke` is wake_up_process's result. */
void mandarin_linux_count_timeout(struct task_struct *task, bool woke);
/* Count the work item current's worker is running, if it is a worker. */
void mandarin_linux_count_work(void);

#endif
