/* SPDX-License-Identifier: GPL-2.0-or-later */
#ifndef MANDARIN_INTEL_DISPATCH_INTERNAL_H
#define MANDARIN_INTEL_DISPATCH_INTERNAL_H
#include "dispatch.h"

struct mandarin_intel_gpgpu_encoder {
    size_t words;
    void (*pack)(uint32_t *, const struct mandarin_intel_gpgpu_dispatch *);
};

extern const struct mandarin_intel_gpgpu_encoder mandarin_intel_gpgpu_encoder_70;
extern const struct mandarin_intel_gpgpu_encoder mandarin_intel_gpgpu_encoder_75;
extern const struct mandarin_intel_gpgpu_encoder mandarin_intel_gpgpu_encoder_80;
extern const struct mandarin_intel_gpgpu_encoder mandarin_intel_gpgpu_encoder_90;
extern const struct mandarin_intel_gpgpu_encoder mandarin_intel_gpgpu_encoder_110;
extern const struct mandarin_intel_gpgpu_encoder mandarin_intel_gpgpu_encoder_120;

#endif
