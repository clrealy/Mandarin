/* SPDX-License-Identifier: GPL-2.0-or-later */
#ifndef MANDARIN_METAL_LIBRARY_ASSEMBLY_H
#define MANDARIN_METAL_LIBRARY_ASSEMBLY_H
#include "library_manifest.h"
#ifdef __cplusplus
extern "C" {
#endif
#define MANDARIN_METAL_ASSEMBLY_ABI 1u
struct mandarin_metal_assembly_options {
   uint32_t size, abi, max_entries, reserved;
   uint64_t max_input_bytes, max_metadata_bytes;
};
enum mandarin_metal_assembly_status {
   MANDARIN_METAL_ASSEMBLY_OK,
   MANDARIN_METAL_ASSEMBLY_INPUT,
   MANDARIN_METAL_ASSEMBLY_ABI_MISMATCH,
   MANDARIN_METAL_ASSEMBLY_LIMIT,
   MANDARIN_METAL_ASSEMBLY_ALLOCATION,
   MANDARIN_METAL_ASSEMBLY_CONTAINER,
   MANDARIN_METAL_ASSEMBLY_AIR,
   MANDARIN_METAL_ASSEMBLY_IDENTITY,
   MANDARIN_METAL_ASSEMBLY_REFLECTION,
   MANDARIN_METAL_ASSEMBLY_SOURCE,
};
struct mandarin_metal_assembly_error {
   uint32_t size, abi, status, input_status, air_kind, air_instruction;
   uint64_t input_offset;
   char detail[256];
};
struct mandarin_metal_assembly;

/* Hosted local owner only, never a pointer IPC format. Standard libc owns the
 * copied metadata; the canonical Rust input handle owns original bytes. LLVM
 * callback views are copied before callback return. No LLVM or request/output
 * pointer, device, connection, pipeline or GPU object escapes this assembly.
 *
 * Options require exact size/ABI1 and nonzero explicit bounds. Metadata budget
 * covers all retained C owner/records/pointers/strings, excluding the separately
 * bounded Rust input and normal transient LLVM/Foundation allocations. Defaults
 * are 64MiB input, 16MiB retained metadata, 256 entries. No partial owner is
 * published: failure preserves the empty output slot; error is optional complete
 * writable storage. Input/output/error/owner storage must be disjoint, readable
 * or writable as indicated and not concurrently mutated/destroyed. */
/* Archive admission additionally requires exactly the canonical six required
 * function tags and absent/ENDT-only public/private/header metadata. Nonempty
 * unqualified extensions refuse before any reflection flags are published. */
struct mandarin_metal_assembly_options mandarin_metal_assembly_default_options(void);
enum mandarin_metal_assembly_status mandarin_metal_assemble_archive(
   const struct mandarin_metal_assembly_options *options,
   const void *bytes, size_t byte_count, struct mandarin_metal_assembly **output,
   struct mandarin_metal_assembly_error *error);

/* Source request/output MUST come from a successful invocation of the existing
 * qualified adapter by the trusted compiler owner. This is an integrity and
 * consistency boundary, not authentication of caller-created C structs. It
 * reuses validate_request and checks source/AIR hashes and exact metadata facts;
 * llvm.ident is never used to manufacture compiler provenance. The caller may
 * dispose source/request/output storage after success. No compiler invocation,
 * dylib loading, source option mapping or hardware call is made here. */
enum mandarin_metal_assembly_status mandarin_metal_assemble_source(
   const struct mandarin_metal_assembly_options *options,
   const struct mandarin_msl_apple_config *config,
   const struct mandarin_msl_request *request, const struct mandarin_msl_output *compiled,
   struct mandarin_metal_assembly **output, struct mandarin_metal_assembly_error *error);

/* Selected-stage compiler input, not a complete public Metal library. This
 * additive owner mode cannot be consumed through assembly_manifest (returns
 * NULL). TYPE is the actual canonical vertex0/fragment1 value, never kernel2.
 * identity has no compute reflection/ENTRY flags; reflection is the actual
 * deep-owned stage descriptor. provenance retains original input, target and
 * qualified source-request/build facts, with entries=NULL/entry_count=0 because
 * this view selects one stage rather than claiming a complete library manifest.
 * archive_index is UINT32_MAX for source; pointers are same-process immutable
 * borrows until owner destruction, never an IPC format or resource authority. */
struct mandarin_metal_stage_view {
   uint32_t size, abi, archive_index, reserved;
   const struct mandarin_metal_library_manifest *provenance;
   const struct mandarin_metal_function_record *identity;
   const struct mandarin_air_stage_entry *reflection;
};
enum mandarin_metal_assembly_status mandarin_metal_assemble_selected_stage_archive(
   const struct mandarin_metal_assembly_options *, const void *, size_t,
   uint32_t archive_index, enum mandarin_air_stage expected_stage,
   struct mandarin_metal_assembly **, struct mandarin_metal_assembly_error *);
enum mandarin_metal_assembly_status mandarin_metal_assemble_selected_stage_source(
   const struct mandarin_metal_assembly_options *, const struct mandarin_msl_apple_config *,
   const struct mandarin_msl_request *, const struct mandarin_msl_output *,
   const char *entry_name, size_t entry_name_bytes, enum mandarin_air_stage,
   struct mandarin_metal_assembly **, struct mandarin_metal_assembly_error *);
const struct mandarin_metal_stage_view *mandarin_metal_assembly_stage(
   const struct mandarin_metal_assembly *);

/* Views are immutable and valid only while this unique owner is retained. They
 * can be passed to the real same-CPU library constructor, which makes its own
 * owned snapshot. Serialize destruction with ALL borrowed accesses. No pointer
 * in these views may be serialized into IPC. NULL or selected-stage owner yields NULL compute manifest. */
const struct mandarin_metal_library_manifest *mandarin_metal_assembly_manifest(
   const struct mandarin_metal_assembly *owner);
enum mandarin_metal_assembly_status mandarin_metal_assembly_original(
   const struct mandarin_metal_assembly *owner, struct mandarin_metal_input_view *view,
   struct mandarin_metal_assembly_error *error);
void mandarin_metal_assembly_destroy(struct mandarin_metal_assembly **owner);
#ifdef __cplusplus
}
#endif
#endif
