// SPDX-License-Identifier: GPL-2.0-or-later
/* The selected domain's fatal Linux API boundary. Reporting and a terminal
 * stop are real; SMP arbitration, notifiers, crash dumps and reboot are not
 * provided by this serialized execution environment. */
#include <linux/panic.h>
#include <linux/sprintf.h>
#include <mandarin/linux.h>

/* Mandarin's panics never return, so no console is ever left mid-oops. */
int oops_in_progress;

void vpanic(const char *fmt, va_list args)
{
	/* Same bounded message size as the selected printk adapter. Keep storage
	 * local so a logger's own formatting cannot overwrite the fatal report.
	 * This needs no allocation, quiescent point, task or scheduler service. */
	char message[1024];
	vscnprintf(message, sizeof(message), fmt, args);
	mandarin_linux_fatal(message);
}

void panic(const char *fmt, ...)
{
	va_list args;
	va_start(args, fmt);
	vpanic(fmt, args);
}

#ifdef MANDARIN_LINUX_PANIC_TEST
#include <linux/irqflags.h>
#include <linux/preempt.h>
#include <linux/printk.h>
#include <linux/string.h>
#include <mandarin/task.h>
#include <mandarin/test.h>

/* The existing hosted fatal witness verifies SIGILL after a logger returns.
 * An assertion failure, premature trap, normal return or missing report fails.
 * The signal handler reads only this sig_atomic_t-compatible int witness. */
int mandarin_taint_test_stops(void (*operation)(void), volatile int *witness, int expected);
static volatile int reported;
static struct mandarin_linux_lease expected_lease;
static const char *expected_message;
static int expected_preempt;
static bool long_report;

static void report(void *context, int level, const char *message)
{
	assert(context == &expected_lease && level == LOGLEVEL_EMERG);
	assert(mandarin_linux_lease_matches(&expected_lease));
	assert(preempt_count() == expected_preempt);
	assert(!reported);
	if (long_report) {
		assert(strlen(message) == 1023);
		for (unsigned int i = 0; i < 1023; i++)
			assert(message[i] == 'x');
	} else {
		assert(!strcmp(message, expected_message));
	}
	reported = 1;
}

static void formatted_panic(void)
{
	panic("failure %s %d %#llx %.3s", "selected", -17, 0x123456789abcdef0ULL, "bounded");
}

static void call_vpanic(const char *fmt, ...) __noreturn __printf(1, 2);
static void call_vpanic(const char *fmt, ...)
{
	va_list args;
	va_start(args, fmt);
	vpanic(fmt, args);
}

static void direct_vpanic(void)
{
	call_vpanic("va_list %u %s", 42U, "retained");
}

static void bounded_panic(void)
{
	char text[2048];
	memset(text, 'x', sizeof(text) - 1);
	text[sizeof(text) - 1] = '\0';
	panic("%s", text);
}

static void critical_panic(void)
{
	preempt_disable();
	raw_local_irq_disable();
	expected_preempt = 1;
	mandarin_linux_lease_snapshot(&expected_lease);
	panic("critical failure");
}

static void no_logger(void)
{
	mandarin_linux_exit();
	mandarin_linux_enter(&mandarin_linux_bare);
	panic("terminal without logger");
}

static void outside_owner(void)
{
	mandarin_linux_exit();
	panic("no admitted report owner");
}

int main(void)
{
	const struct mandarin_linux_services services = {.log = report};
	const struct mandarin_linux_owner owner = {.services = &services, .context = &expected_lease};
	mandarin_linux_enter(&owner);
	mandarin_linux_lease_snapshot(&expected_lease);
	expected_message = "failure selected -17 0x123456789abcdef0 bou";
	assert(mandarin_taint_test_stops(formatted_panic, &reported, 1));
	expected_message = "va_list 42 retained";
	assert(mandarin_taint_test_stops(direct_vpanic, &reported, 1));
	long_report = true;
	assert(mandarin_taint_test_stops(bounded_panic, &reported, 1));
	long_report = false;
	expected_message = "critical failure";
	assert(mandarin_taint_test_stops(critical_panic, &reported, 1));
	assert(mandarin_test_traps(no_logger));
	assert(mandarin_test_traps(outside_owner));
	assert(!reported && mandarin_linux_lease_matches(&expected_lease));
	mandarin_linux_exit();
	printf("Linux panic: formatted emergency reports, bounded storage and terminal failure passed\n");
	return 0;
}
#endif
