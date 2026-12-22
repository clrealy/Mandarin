/* SPDX-License-Identifier: GPL-2.0-or-later */
#ifndef MANDARIN_ACPI_BRIDGE_H
#define MANDARIN_ACPI_BRIDGE_H
#include "acpi/acpi.h"
/* Every callback is mandatory, even in interpreter mode. Missing operations must
 * return their real ACPICA error; void callbacks must fulfil their contract. */
#define MANDARIN_ACPI_SERVICES_ABI_VERSION 2u
struct mandarin_acpi_services {
    u32 abi_version;
    u32 abi_bytes;
    void *context;
    acpi_physical_address root;
    u64 capabilities;
    void *(*allocate)(void *, u64);
    void (*free)(void *, void *);
    void *(*map)(void *, u64, u64);
    void (*unmap)(void *, void *, u64);
    acpi_status (*create_lock)(void *, void **);
    void (*delete_lock)(void *, void *);
    u64 (*acquire_lock)(void *, void *);
    void (*release_lock)(void *, void *, u64);
    acpi_status (*create_semaphore)(void *, u32, u32, void **);
    acpi_status (*delete_semaphore)(void *, void *);
    acpi_status (*wait_semaphore)(void *, void *, u32, u16);
    acpi_status (*signal_semaphore)(void *, void *, u32);
    acpi_status (*install_interrupt)(void *, u32, acpi_osd_handler, void *);
    acpi_status (*remove_interrupt)(void *, u32, acpi_osd_handler);
    u64 (*thread_id)(void *);
    acpi_status (*execute)(void *, u32, acpi_osd_exec_callback, void *);
    acpi_status (*drain_work)(void *);
    void (*sleep)(void *, u64);
    void (*stall)(void *, u32);
    acpi_status (*read_port)(void *, u64, u32 *, u32);
    acpi_status (*write_port)(void *, u64, u32, u32);
    /* Hardware registers and every AML SystemMemory field access. */
    acpi_status (*read_memory)(void *, u64, u64 *, u32);
    acpi_status (*write_memory)(void *, u64, u64, u32);
    acpi_status (*read_pci)(void *, struct acpi_pci_id *, u32, u64 *, u32);
    acpi_status (*write_pci)(void *, struct acpi_pci_id *, u32, u64, u32);
    u64 (*timer)(void *);
    acpi_status (*signal)(void *, u32, void *);
    void (*log)(void *, const char *, u64);
    void (*flush_cache)(void *);
    /* Close work admission, mask/synchronize SCI/OpRegion callbacks, then drain.
     * On failure ownership is permanently quarantined, never freed/reused. */
    acpi_status (*quiesce)(void *);
    void (*destroy)(void *);
    void (*fatal)(void *, acpi_status); /* must not return */
    /* Immediate actual-role check, before any C handler removal mutation. */
    acpi_status (*preflight_wait_events)(void *);
};
#define MANDARIN_ACPI_FULL_CAPABILITIES 15ull /* SCI, deferred work, regions, IRQ-safe allocation */
acpi_status mandarin_acpi_start(const struct mandarin_acpi_services *, u8);
acpi_status mandarin_acpi_stop(void);
acpi_status mandarin_acpi_initialize_devices(void);
const char *mandarin_acpi_status_name(acpi_status);
acpi_status mandarin_acpi_preflight_wait_events(void);
acpi_status mandarin_acpi_evaluate(acpi_handle, const char *, union acpi_object *, u32, struct acpi_buffer *);
acpi_status mandarin_acpi_walk(const char *, acpi_walk_callback, void *);
acpi_status mandarin_acpi_walk_processors(acpi_walk_callback, void *);
acpi_status mandarin_acpi_processor_id(acpi_handle, u32 *);
u64 mandarin_acpi_layout(u32);
acpi_status mandarin_acpi_guard_enter(void **, u64 *);
void mandarin_acpi_guard_leave(void *);
u8 mandarin_acpi_namespace_valid(void);
acpi_status mandarin_acpi_bind_node(acpi_handle, u64);
/* Retain driver callback storage until core termination, then retire it while
 * the original OSL provider is still alive. Failed shutdown retains the list. */
acpi_status mandarin_acpi_retain_context(acpi_status (*)(void *), acpi_status (*)(void *), acpi_status (*)(void *), void *);
u8 mandarin_acpi_arbitration_ready(void);
/* Where AML runs: the running method's path ("\\" for a table's
 * module-level code), the opcode it executes, its offset in the method's
 * AML, and whether a While loop holds it; found is 0 outside AML. */
struct mandarin_acpi_location {
    char path[128];
    u32 offset;
    u16 opcode;
    u8 in_loop;
    u8 found;
};
void mandarin_acpi_locate(struct mandarin_acpi_location *);
/* Bound the interpreter's time in the native call that follows to `ticks`
 * 100 ns units; end returns 1, and where AML was, when it ran out. */
void mandarin_acpi_bound_begin(u64 ticks);
u8 mandarin_acpi_bound_end(struct mandarin_acpi_location *);
#endif
