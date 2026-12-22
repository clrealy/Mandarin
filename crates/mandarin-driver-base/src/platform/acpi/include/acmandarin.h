/* SPDX-License-Identifier: GPL-2.0-or-later */
#ifndef MANDARIN_ACPI_ENVIRONMENT
#define MANDARIN_ACPI_ENVIRONMENT
#include <stddef.h>
#include <stdarg.h>
#define ACPI_MACHINE_WIDTH 64
#define COMPILER_DEPENDENT_INT64 long long
#define COMPILER_DEPENDENT_UINT64 unsigned long long
#define ACPI_USE_SYSTEM_CLIBRARY
#define ACPI_MISALIGNMENT_NOT_SUPPORTED /* Portable byte-copy branch: no C alignment UB. */
#define ACPI_USE_LOCAL_CACHE
#define ACPI_USE_DO_WHILE_0
#define ACPI_STRUCT_INIT(field, value) .field = value
#define ACPI_OFFSET(type, field) __builtin_offsetof(type, field)
#define acpi_uintptr_t __UINTPTR_TYPE__
#define __init
#define __iomem

/* The firmware Global Lock must retain real atomic effects, including its
 * pending bit. The bridge implements the ACPI FACS lock algorithm. */
unsigned char mandarin_acpi_global_acquire(volatile unsigned int *lock);
unsigned char mandarin_acpi_global_release(volatile unsigned int *lock);
#define ACPI_ACQUIRE_GLOBAL_LOCK(facs, acquired) \
    ((acquired) = mandarin_acpi_global_acquire(&(facs)->global_lock))
#define ACPI_RELEASE_GLOBAL_LOCK(facs, pending) \
    ((pending) = mandarin_acpi_global_release(&(facs)->global_lock))
void mandarin_acpi_flush_cpu_cache(void);
#define ACPI_FLUSH_CPU_CACHE() mandarin_acpi_flush_cpu_cache()

#define memcpy mandarin_acpi_memcpy
#define memmove mandarin_acpi_memmove
#define memset mandarin_acpi_memset
#define memcmp mandarin_acpi_memcmp
#define strlen mandarin_acpi_strlen
#define strnlen mandarin_acpi_strnlen
#define strcpy mandarin_acpi_strcpy
#define strncpy mandarin_acpi_strncpy
#define strcat mandarin_acpi_strcat
#define strncat mandarin_acpi_strncat
#define strcmp mandarin_acpi_strcmp
#define strncmp mandarin_acpi_strncmp
#define strrchr mandarin_acpi_strrchr
#define strstr mandarin_acpi_strstr
#define strtoul mandarin_acpi_strtoul
#define snprintf mandarin_acpi_snprintf
#define vsnprintf mandarin_acpi_vsnprintf
#define sprintf mandarin_acpi_sprintf
void *memcpy(void *, const void *, size_t);
void *memmove(void *, const void *, size_t);
void *memset(void *, int, size_t);
int memcmp(const void *, const void *, size_t);
size_t strlen(const char *);
size_t strnlen(const char *, size_t);
char *strcpy(char *, const char *);
char *strncpy(char *, const char *, size_t);
char *strcat(char *, const char *);
char *strncat(char *, const char *, size_t);
int strcmp(const char *, const char *);
int strncmp(const char *, const char *, size_t);
/* ACPICA's acgccex.h undefines a strchr macro, so its private name is the
 * assembler's: no other C library's strchr meets it at link time. */
char *strchr(const char *, int) __asm__("mandarin_acpi_strchr");
char *strrchr(const char *, int);
char *strstr(const char *, const char *);
unsigned long strtoul(const char *, char **, int);
int snprintf(char *, unsigned long long, const char *, ...);
int vsnprintf(char *, unsigned long long, const char *, va_list);
int sprintf(char *, const char *, ...);
static inline int isdigit(int c) { return c >= '0' && c <= '9'; }
static inline int islower(int c) { return c >= 'a' && c <= 'z'; }
static inline int isupper(int c) { return c >= 'A' && c <= 'Z'; }
static inline int isalpha(int c) { return islower(c) || isupper(c); }
static inline int isalnum(int c) { return isalpha(c) || isdigit(c); }
static inline int isspace(int c) { return c == ' ' || (c >= '\t' && c <= '\r'); }
static inline int isprint(int c) { return c >= 0x20 && c <= 0x7e; }
static inline int isxdigit(int c) { return isdigit(c) || (c >= 'a' && c <= 'f') || (c >= 'A' && c <= 'F'); }
static inline int toupper(int c) { return islower(c) ? c - 'a' + 'A' : c; }
static inline int tolower(int c) { return isupper(c) ? c - 'A' + 'a' : c; }
#endif
