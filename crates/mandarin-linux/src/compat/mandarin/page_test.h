/* SPDX-License-Identifier: GPL-2.0-or-later */
#ifndef MANDARIN_PAGE_TEST_H
#define MANDARIN_PAGE_TEST_H
/* A few real pages behind Linux's page allocator, for hosted tests of code that
 * needs struct pages. Pages are never reused. */
#include <linux/mm.h>
#include <mandarin/page.h>
#include <mandarin/test.h>

#define MANDARIN_TEST_PAGES 8UL
#define MANDARIN_TEST_PHYSICAL 0x36000000ULL

static u8 *mandarin_test_memory;
static u64 mandarin_test_physical[MANDARIN_TEST_PAGES];
static size_t mandarin_test_used;

static int mandarin_test_validate_pages(void *context, u32 gfp, unsigned int order, bool atomic)
{
	(void)context;
	(void)gfp;
	(void)atomic;
	return mandarin_test_used + (1UL << order) <= MANDARIN_TEST_PAGES ? 0 : -ENOMEM;
}

static int mandarin_test_allocate_pages(void *context, u32 gfp, unsigned int order, bool atomic,
				     struct mandarin_linux_page_allocation *result)
{
	assert(!mandarin_test_validate_pages(context, gfp, order, atomic));
	size_t count = 1UL << order, first = mandarin_test_used;

	for (size_t i = 0; i < count; i++)
		mandarin_test_physical[first + i] = MANDARIN_TEST_PHYSICAL + (u64)(first + i) * PAGE_SIZE;
	*result = (struct mandarin_linux_page_allocation){
		.pin = mandarin_test_physical + first,
		.cpu_base = mandarin_test_memory + first * PAGE_SIZE,
		.physical_pages = mandarin_test_physical + first,
		.page_count = count,
	};
	mandarin_test_used += count;
	return 0;
}

static void mandarin_test_release_pages(void *context, void *pin)
{
	(void)context;
	(void)pin;
}

static inline void mandarin_test_register_pages(void)
{
	size_t bytes = MANDARIN_TEST_PAGES * PAGE_SIZE;

	mandarin_test_memory = aligned_alloc(bytes, bytes);
	assert(mandarin_test_memory);
	const struct mandarin_linux_page_reservation reservation = {
		.generation = 1,
		.physical_base = MANDARIN_TEST_PHYSICAL,
		.cpu_base = mandarin_test_memory,
		.page_count = MANDARIN_TEST_PAGES,
	};
	const struct mandarin_linux_page_ops pages = {
		.validate = mandarin_test_validate_pages,
		.allocate = mandarin_test_allocate_pages,
		.release = mandarin_test_release_pages,
	};
	assert(!mandarin_linux_page_catalog_register(&reservation, &pages, NULL));
}
#endif
