// SPDX-License-Identifier: GPL-2.0-or-later
/* The execution Mandarin gives Linux code: one owner at a time, on one context
 * that nothing preempts or interrupts. */
#include <mandarin/catalogue.h>
#include <linux/bug.h>
#include <linux/irqflags.h>
#include <linux/panic.h>
#include <linux/bottom_half.h>
#include <linux/processor.h>
#include <linux/preempt.h>
#include <linux/thread_info.h>
#include <mandarin/atomic_callback.h>
#include <mandarin/linux.h>
#include <mandarin/page.h>
#include <mandarin/task.h>

static const struct mandarin_linux_services no_services;
const struct mandarin_linux_owner mandarin_linux_bare = {.services = &no_services};

static bool running;
static const struct mandarin_linux_owner *owner;
/* Logical entry identity. A qualified task switch preserves this generation;
 * a complete exit/reenter always issues a fresh one, even for the same owner. */
static u64 entry_serial, entry_generation;
/* No interrupt reaches Linux code. This is only its simulated local state. */
static unsigned long irq_flags = ARCH_IRQ_ENABLED;
/* Linux headers keep actual nested atomic/read-side state here. */
struct thread_info mandarin_thread_info;

/* Only the task adapter calls these under the real same-CPU switch exclusion.
 * A suspended task retains its borrowed owner/context and critical metadata. */
void mandarin_linux_lease_snapshot(struct mandarin_linux_lease *lease)
{
	bool entered = __atomic_load_n(&running, __ATOMIC_ACQUIRE);
	if (entered != (owner != NULL) || entered != (entry_generation != 0))
		__builtin_trap();
	*lease = (struct mandarin_linux_lease){.owner = owner, .irq_flags = irq_flags,
		.generation = entry_generation};
}

bool mandarin_linux_lease_matches(const struct mandarin_linux_lease *lease)
{
	return __atomic_load_n(&running, __ATOMIC_ACQUIRE) == (lease->owner != NULL) &&
	       owner == lease->owner && irq_flags == lease->irq_flags &&
	       entry_generation == lease->generation &&
	       (lease->owner != NULL) == (lease->generation != 0);
}

void mandarin_linux_lease_suspend(const struct mandarin_linux_lease *lease)
{
	if (mandarin_linux_atomic_callback_active() || !mandarin_linux_lease_matches(lease))
		__builtin_trap();
	owner = NULL;
	entry_generation = 0;
	irq_flags = ARCH_IRQ_ENABLED;
	if (lease->owner)
		__atomic_store_n(&running, false, __ATOMIC_RELEASE);
}

bool mandarin_linux_lease_resume(const struct mandarin_linux_lease *lease)
{
	/* Validate the saved continuation before ANY mutation. The internal task
	 * state machine additionally owns resume-once/actual-owner authority. */
	if (mandarin_linux_atomic_callback_active() ||
	    (lease->owner != NULL) != (lease->generation != 0) ||
	    lease->generation > entry_serial ||
	    (lease->irq_flags != ARCH_IRQ_ENABLED && lease->irq_flags != ARCH_IRQ_DISABLED) ||
	    (!lease->owner && lease->irq_flags != ARCH_IRQ_ENABLED) || owner || entry_generation ||
	    irq_flags != ARCH_IRQ_ENABLED)
		return false;
	if (!lease->owner)
		return !__atomic_load_n(&running, __ATOMIC_ACQUIRE);
	bool expected = false;
	if (!__atomic_compare_exchange_n(&running, &expected, true, false,
					__ATOMIC_ACQUIRE, __ATOMIC_RELAXED))
		return false;
	owner = lease->owner;
	entry_generation = lease->generation;
	irq_flags = lease->irq_flags;
	return true;
}

bool mandarin_linux_try_enter(const struct mandarin_linux_owner *next)
{
	if (!next || !next->services || mandarin_linux_kernel_entry(next))
		__builtin_trap();
	bool expected = false;
	if (!__atomic_compare_exchange_n(&running, &expected, true, false,
					__ATOMIC_ACQUIRE, __ATOMIC_RELAXED))
		return false;
	if (owner || entry_generation || preempt_count() || irq_flags != ARCH_IRQ_ENABLED)
		__builtin_trap();
	if (entry_serial == ~(u64)0)
		__builtin_trap(); /* Never wrap/reissue a logical entry identity. */
	owner = next;
	entry_generation = ++entry_serial;
	return true;
}

void mandarin_linux_enter(const struct mandarin_linux_owner *next)
{
	while (!mandarin_linux_try_enter(next))
		cpu_relax();
}

void mandarin_linux_exit(void)
{
	if (!mandarin_linux_quiescent())
		__builtin_trap();
	mandarin_linux_printk_flush();
	mandarin_linux_pages_finish();
	if (!mandarin_linux_quiescent())
		__builtin_trap();
	owner = NULL;
	entry_generation = 0;
	__atomic_store_n(&running, false, __ATOMIC_RELEASE);
}

const struct mandarin_linux_owner *mandarin_linux_owner(void)
{
	if (!owner)
		__builtin_trap();
	return owner;
}

void mandarin_linux_unsupported(const char *operation)
{
	const struct mandarin_linux_owner *current_owner = mandarin_linux_owner();
	if (!current_owner->services->unsupported)
		__builtin_trap();
	current_owner->services->unsupported(current_owner->context, operation);
}

void mandarin_linux_warn(const char *file, int line, const char *condition, unsigned int flags)
{
	const struct mandarin_linux_owner *current_owner = mandarin_linux_owner();
	if (current_owner->services->warn)
		current_owner->services->warn(current_owner->context, file, line, condition);
	/* Same taint encoding consumed by original BUG_GET_TAINT. */
	add_taint(flags >> 8, LOCKDEP_STILL_OK);
}

/* A terminal selected-domain stop, not Linux panic/reboot/crash dumping. */
void mandarin_linux_fatal(const char *message)
{
	const struct mandarin_linux_owner *current_owner = mandarin_linux_owner();
	if (current_owner->services->log)
		current_owner->services->log(current_owner->context, LOGLEVEL_EMERG, message);
	/* The owner names the stop, where it has its own, instead of the trap. */
	if (current_owner->services->fatal)
		current_owner->services->fatal(current_owner->context, message);
	/* A returning logger or owner cannot turn this failure into a successful
	 * return. */
	__builtin_trap();
}

unsigned long arch_local_save_flags(void)
{
	(void)mandarin_linux_owner();
	return irq_flags;
}

void arch_local_irq_restore(unsigned long flags)
{
	(void)mandarin_linux_owner();
	if (flags != ARCH_IRQ_ENABLED && flags != ARCH_IRQ_DISABLED)
		__builtin_trap();
	irq_flags = flags;
	if (flags == ARCH_IRQ_ENABLED)
		mandarin_linux_printk_flush();
}

bool mandarin_linux_quiescent(void)
{
	(void)mandarin_linux_owner();
	return !mandarin_linux_atomic_callback_active() &&
	       !mandarin_linux_rcu_callback_active() &&
	       !preempt_count() && irq_flags == ARCH_IRQ_ENABLED;
}

#ifdef MANDARIN_LINUX_ENTRY_GENERATION_TEST
#include <mandarin/test.h>
static void exhaust_generation(void)
{
 entry_serial = ~(u64)0;
 mandarin_linux_enter(&mandarin_linux_bare);
}
int main(void)
{
 struct mandarin_linux_lease taskless, first, same, other, restored;
 mandarin_linux_lease_snapshot(&taskless);
 assert(!taskless.owner && !taskless.generation && mandarin_linux_lease_matches(&taskless));
 mandarin_linux_enter(&mandarin_linux_bare);
 mandarin_linux_lease_snapshot(&first);
 assert(first.owner == &mandarin_linux_bare && first.generation);
 mandarin_linux_exit();
 assert(!mandarin_linux_lease_matches(&first));
 mandarin_linux_enter(&mandarin_linux_bare);
 mandarin_linux_lease_snapshot(&same);
 assert(same.generation > first.generation && !mandarin_linux_lease_matches(&first));
 /* A task switch is continuation, unlike exit: an intervening owner gets a
  * fresh serial, then resume restores the exact saved logical entry. */
 mandarin_linux_lease_suspend(&same);
 mandarin_linux_lease_snapshot(&taskless);
 assert(!taskless.owner && !taskless.generation);
 const struct mandarin_linux_services services = {};
 const struct mandarin_linux_owner different = {.services=&services,.context=&other};
 mandarin_linux_enter(&different);
 mandarin_linux_lease_snapshot(&other);
 assert(other.owner==&different && other.generation > same.generation);
 mandarin_linux_exit();
 struct mandarin_linux_lease invalid = same;
 invalid.generation=0;
 assert(!mandarin_linux_lease_resume(&invalid) && mandarin_linux_lease_matches(&taskless));
 invalid=taskless; invalid.generation=first.generation;
 assert(!mandarin_linux_lease_resume(&invalid) && mandarin_linux_lease_matches(&taskless));
 invalid=same; invalid.generation=~(u64)0;
 assert(!mandarin_linux_lease_resume(&invalid) && mandarin_linux_lease_matches(&taskless));
 assert(mandarin_linux_lease_resume(&same));
 mandarin_linux_lease_snapshot(&restored);
 assert(restored.owner==same.owner && restored.generation==same.generation &&
	    mandarin_linux_lease_matches(&same) && !mandarin_linux_lease_matches(&other));
 assert(!mandarin_linux_lease_resume(&other) && mandarin_linux_lease_matches(&same));
 mandarin_linux_exit();
 assert(mandarin_test_traps(exhaust_generation));
 mandarin_linux_lease_snapshot(&taskless);
 assert(!taskless.owner && !taskless.generation);
 printf("Linux entry generation: real entry identity, task continuation and no wrap fixtures passed\n");
 return 0;
}
#endif
