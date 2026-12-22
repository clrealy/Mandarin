/* SPDX-License-Identifier: GPL-2.0-or-later */
#ifndef MANDARIN_REGISTRY_FIXTURE_H
#define MANDARIN_REGISTRY_FIXTURE_H
#include <linux/module.h>
#include <mandarin/registry.h>
/* Authored controlled fixture effects; never substitutes for driver services. */
void mandarin_registry_fixture_event(unsigned int value);
extern const struct mandarin_linux_registry_image mandarin_linux_fixture_image;
const struct kernel_param *mandarin_fixture_first_count(void);
const struct kernel_param *mandarin_fixture_first_borrowed(void);
const struct kernel_param *mandarin_fixture_second_count(void);
const struct kernel_param *mandarin_fixture_third_count(void);
#endif
