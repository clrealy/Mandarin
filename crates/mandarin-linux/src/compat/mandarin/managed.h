/* SPDX-License-Identifier: GPL-2.0-or-later */
#ifndef MANDARIN_MANAGED_KTHREAD_H
#define MANDARIN_MANAGED_KTHREAD_H
#include <linux/types.h>
struct mandarin_linux_owner;
struct mandarin_linux_managed_lease;
/* Actual C-owned lease born only in PID1 managed_create, never a task pointer
 * adoption. Existing-ref get/put are bounded, allocation/wait/current-free.
 * Caller already owns a real live lease reference; root equality is only a
 * negative consistency check. Producer put cannot free Rust's initial owner. */
bool mandarin_linux_managed_lease_get(struct mandarin_linux_managed_lease *,
    const struct mandarin_linux_owner *);
void mandarin_linux_managed_lease_put(struct mandarin_linux_managed_lease *,
    const struct mandarin_linux_owner *);
void mandarin_linux_managed_native_retired(struct mandarin_linux_managed_lease *,
    const struct mandarin_linux_owner *);
void *mandarin_linux_managed_lease_context(struct mandarin_linux_managed_lease *,
    const struct mandarin_linux_owner *);
/* Source events describe actual private constructor branches. None alone
 * constructs native no-publication, callback completion or a source join. */
enum mandarin_linux_managed_event {
    MANDARIN_MANAGED_WAIT_INTERRUPTED = 1,
    MANDARIN_MANAGED_CREATE_FAILED,
    MANDARIN_MANAGED_CHILD_ABANDONED,
    MANDARIN_MANAGED_CALLBACK_SKIPPED,
    MANDARIN_MANAGED_CALLER_RETURNED,
    MANDARIN_MANAGED_NATIVE_RETIRED,
    MANDARIN_MANAGED_PRODUCERS_JOINED,
};
void mandarin_linux_managed_source_event(void *context,
    struct mandarin_linux_managed_lease *, const struct mandarin_linux_owner *,
    unsigned int event, int result);
/* Actual PID1 source process ONLY. Returns a retained lease even when the
 * original creation wait reports EINTR; caller must not infer NoChild from
 * result. Context/code/job is retained BEFORE this may queue or block.
 * A negative return with *lease==NULL means constructor had no C allocation;
 * no original create_info was allocated/queued by that precise branch. */
int mandarin_linux_managed_create(const struct mandarin_linux_owner *, void *context,
    int (*threadfn)(void *), struct mandarin_linux_managed_lease **lease);
/* Actual C producer closure plus initial-owner uniqueness is checked here,
 * never inferred from errno/refcount alone. Called only by actual PID1 after
 * native child metadata/stack closure when any birth was associated. */
int mandarin_linux_managed_lease_release(struct mandarin_linux_managed_lease *,
    const struct mandarin_linux_owner *);
#endif
