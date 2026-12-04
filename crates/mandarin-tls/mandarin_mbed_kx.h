/* Checked opaque crypto adapter. Original Mandarin glue, GPL-2.0-or-later. */
#ifndef MANDARIN_MBED_KX_H
#define MANDARIN_MBED_KX_H
#include <stddef.h>
struct mandarin_mbed_kx;
typedef int (*mandarin_mbed_rng)(void *, unsigned char *, size_t);
/* kind 1: X25519; kind 2: secp256r1. Outputs stay unchanged on failure. */
int mandarin_mbed_kx_new(unsigned kind, mandarin_mbed_rng, void *,
                      struct mandarin_mbed_kx **, unsigned char *, size_t, size_t *);
int mandarin_mbed_kx_shared(struct mandarin_mbed_kx *, const unsigned char *, size_t,
                         mandarin_mbed_rng, void *, unsigned char *, size_t);
void mandarin_mbed_kx_free(struct mandarin_mbed_kx *);
#endif
