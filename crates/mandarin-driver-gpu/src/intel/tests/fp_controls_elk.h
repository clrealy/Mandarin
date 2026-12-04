/* SPDX-License-Identifier: GPL-2.0-or-later */
#ifndef MANDARIN_INTEL_FP_CONTROLS_ELK_H
#define MANDARIN_INTEL_FP_CONTROLS_ELK_H
#include <stdbool.h>
struct elk_compiler;
struct mandarin_intel_fp_stats {
    unsigned writes, clear, preserve, floating, conversions, swsb_syncs;
};
void mandarin_intel_elk_fp_control_stats(const struct elk_compiler *, const void *, unsigned,
                                     const char *, bool, struct mandarin_intel_fp_stats *);
#endif
