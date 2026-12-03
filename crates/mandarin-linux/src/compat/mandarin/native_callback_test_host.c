// SPDX-License-Identifier: GPL-2.0-or-later
/* The standalone C suites use the sanitized common archive with a bare owner.
 * They have no Rust task broker or timer delivery owner. Trap if a suite
 * reaches either boundary so it cannot pass on fabricated native state.
 * The Rust-hosted task suites link the real providers instead. */
#include <mandarin/managed.h>
#include <mandarin/task_bootstrap.h>
#include <mandarin/test.h>
#include <mandarin/timer.h>

#define UNUSED __attribute__((unused))
#define REFUSE() mandarin_test_fail(__FILE__, __LINE__, __func__)

int mandarin_linux_task_stack_allocate(struct mandarin_linux_task_birth *birth UNUSED,
    int node UNUSED, bool *unexposed UNUSED)
{
    REFUSE();
}

void mandarin_linux_task_native_source_freed(struct mandarin_linux_task *task UNUSED,
    const struct mandarin_linux_owner *owner UNUSED, u64 generation UNUSED)
{
    REFUSE();
}

void mandarin_linux_task_native_source_tail(struct mandarin_linux_task *task UNUSED,
    const struct mandarin_linux_owner *owner UNUSED, u64 generation UNUSED)
{
    REFUSE();
}

void mandarin_linux_task_native_abort(struct mandarin_linux_task *task UNUSED,
    const struct mandarin_linux_owner *owner UNUSED, u64 generation UNUSED)
{
    REFUSE();
}

int mandarin_linux_task_native_thread_prepare(struct mandarin_linux_task *task UNUSED,
    const struct mandarin_linux_owner *owner UNUSED, int (*entry)(void *) UNUSED,
    void *argument UNUSED)
{
    REFUSE();
}

int mandarin_linux_task_native_reserve_rank(struct mandarin_linux_task *task UNUSED,
    const struct mandarin_linux_owner *owner UNUSED, const struct mandarin_linux_task_rank *rank UNUSED)
{
    REFUSE();
}

void mandarin_linux_task_native_publish(struct mandarin_linux_task *task UNUSED,
    const struct mandarin_linux_owner *owner UNUSED, const struct mandarin_linux_task_rank *rank UNUSED)
{
    REFUSE();
}

void mandarin_linux_task_native_activate(struct mandarin_linux_task *task UNUSED,
    const struct mandarin_linux_owner *owner UNUSED)
{
    REFUSE();
}

void mandarin_linux_task_native_terminal_returned(struct mandarin_linux_task *task UNUSED,
    const struct mandarin_linux_owner *owner UNUSED, u64 generation UNUSED)
{
    REFUSE();
}

bool mandarin_linux_task_native_pending(const struct mandarin_linux_owner *owner UNUSED)
{
    REFUSE();
}

int mandarin_linux_task_native_process_one(const struct mandarin_linux_owner *owner UNUSED)
{
    REFUSE();
}

void mandarin_linux_managed_source_event(void *context UNUSED,
    struct mandarin_linux_managed_lease *lease UNUSED, const struct mandarin_linux_owner *owner UNUSED,
    unsigned int event UNUSED, int result UNUSED)
{
    REFUSE();
}

int mandarin_linux_timer_delivery_check(const struct mandarin_linux_timer_delivery *delivery UNUSED,
    const struct mandarin_linux_owner *owner UNUSED)
{
    REFUSE();
}
