/* Fixed allocator ABI supplied by the actual Rust global allocator. */
#ifndef MANDARIN_MBED_ALLOC_H
#define MANDARIN_MBED_ALLOC_H
#include <stddef.h>
void *mandarin_mbedtls_calloc(size_t count,size_t size);
void mandarin_mbedtls_free(void *pointer);
#endif
