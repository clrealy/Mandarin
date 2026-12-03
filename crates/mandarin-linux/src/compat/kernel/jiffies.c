// SPDX-License-Identifier: GPL-2.0-or-later
/* Linux's tick count. As x86's linker script does, jiffies names
 * jiffies_64's low word, which on LP64 is all of it. Service passes advance it
 * (kernel/service.c); until the first it holds INITIAL_JIFFIES. */
#include <linux/jiffies.h>

u64 jiffies_64 __cacheline_aligned_in_smp = INITIAL_JIFFIES;
extern unsigned long volatile jiffies __attribute__((alias("jiffies_64")));

#ifdef MANDARIN_LINUX_JIFFIES_TEST
#include <linux/ratelimit.h>
#include <mandarin/linux.h>
#include <mandarin/test.h>

static unsigned int messages;

static void log_message(void *context, int level, const char *message)
{
	(void)context;
	assert(level == LOGLEVEL_WARNING && strstr(message, "callbacks suppressed"));
	messages++;
}

int main(void)
{
	assert(jiffies == INITIAL_JIFFIES && get_jiffies_64() == INITIAL_JIFFIES);
	WRITE_ONCE(jiffies_64, INITIAL_JIFFIES + 1);
	assert(jiffies == INITIAL_JIFFIES + 1);
	const struct mandarin_linux_services services = {.log = log_message};
	const struct mandarin_linux_owner owner = {.services = &services};
	mandarin_linux_enter(&owner);
	/* Two calls per tenth of a second; the tick moves the window. */
	DEFINE_RATELIMIT_STATE(state, HZ / 10, 2);
	assert(__ratelimit(&state) && __ratelimit(&state));
	assert(!__ratelimit(&state) && !__ratelimit(&state));
	WRITE_ONCE(jiffies_64, jiffies_64 + HZ / 10 - 1);
	assert(!__ratelimit(&state) && !messages);
	WRITE_ONCE(jiffies_64, jiffies_64 + 2);
	assert(__ratelimit(&state));
	/* The original warning is deferred while the rate-limit lock is held. */
	mandarin_linux_printk_flush();
	assert(messages == 1);
	assert(__ratelimit(&state) && !__ratelimit(&state));
	mandarin_linux_exit();
	printf("Linux jiffies: one tick word under both names and tick-driven rate limits passed\n");
	return 0;
}
#endif
