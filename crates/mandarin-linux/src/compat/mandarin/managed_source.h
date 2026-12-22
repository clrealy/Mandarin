/* SPDX-License-Identifier: GPL-2.0-or-later */
#ifndef MANDARIN_MANAGED_SOURCE_H
#define MANDARIN_MANAGED_SOURCE_H
#include <mandarin/managed.h>
/* Original private create_info/self lifetime hooks. Every caller already owns
 * the actual lease; source get/put do not adopt a raw task or kernel identity. */
void mandarin_linux_managed_source_get(struct mandarin_linux_managed_lease *);
void mandarin_linux_managed_source_put(struct mandarin_linux_managed_lease *);
void mandarin_linux_managed_source_queued(struct mandarin_linux_managed_lease *);
void mandarin_linux_managed_source_outcome(struct mandarin_linux_managed_lease *,
    unsigned int event, int result);
#endif
