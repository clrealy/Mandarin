/* SPDX-License-Identifier: GPL-2.0-or-later */
#ifndef MANDARIN_AIR_METADATA_H
#define MANDARIN_AIR_METADATA_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif

#define AIR_MAX_ARGUMENTS 128
#define AIR_MAX_CLIP_DISTANCES 8
#define AIR_MAX_VERTEX_ATTRIBUTES 31u
#define AIR_MAX_RENDER_TARGETS 8u
#define AIR_MAX_PATCH_CONTROL_POINTS 32u
#define AIR_MAX_METADATA_OPERANDS 256
/* Operands of a module-wide list: its entry points or visible functions,
 * which a library compiled from source lists all of in one module. */
#define AIR_MAX_LISTED (1u << 16)
#define AIR_MAX_GLOBALS 4096
#define AIR_MAX_BITCODE_BYTES (64u * 1024u * 1024u)

enum mandarin_air_error_kind {
   MANDARIN_AIR_OK,
   MANDARIN_AIR_INPUT,
   MANDARIN_AIR_LLVM_VERSION,
   MANDARIN_AIR_BITCODE,
   MANDARIN_AIR_VERIFY,
   MANDARIN_AIR_TARGET,
   MANDARIN_AIR_METADATA,
   MANDARIN_AIR_ARGUMENT,
   MANDARIN_AIR_CONTROL_FLOW,
   MANDARIN_AIR_INSTRUCTION,
   MANDARIN_AIR_TYPE,
   MANDARIN_AIR_MEMORY,
   MANDARIN_AIR_LIMIT,
   MANDARIN_AIR_ALLOCATION,
};

struct mandarin_air_error {
   enum mandarin_air_error_kind kind;
   unsigned instruction; /* Zero-based instruction ordinal, not source line. */
   char detail[256];
};

enum mandarin_air_buffer_access {
   MANDARIN_AIR_READ = 1,
   MANDARIN_AIR_WRITE = 2,
   MANDARIN_AIR_READ_WRITE = 3,
};

/* A MTLFunctionConstantValues value, laid out as Metal's: its lanes packed,
 * each bool one byte, a three-lane vector optionally padded to four. */
struct mandarin_air_constant_value {
   unsigned index;
   const void *bytes;
   size_t size;
};
/* The function constant values inspection specializes a module with, as
 * compilation does: an argument a false [[function_constant]] qualifies is
 * then absent. Inspection without them reflects every such argument. */
struct mandarin_air_constants {
   const struct mandarin_air_constant_value *values;
   unsigned count;
};
/* Another name of a visible function a linked module defines. */
struct mandarin_air_alias {
   const char *definition, *name;
};
/* An AIR module linked with the input's, and the values of its function
 * constants: NULL for a module that declares none. */
struct mandarin_air_module {
   const void *bitcode;
   size_t size;
   const struct mandarin_air_constant_value *constants;
   unsigned constant_count;
   /* Nonzero for another specialization of a module the program already
    * holds, by its other function constant values: its definitions link
    * named with the suffix ".mandarin.copy<copy>", as function tables name
    * the functions of that specialization. */
   unsigned copy;
   /* Calls of the visible function `name` reach this module's
    * `definition` (before its copy's suffix): a function descriptor's
    * specializedName names its function so. */
   const struct mandarin_air_alias *aliases;
   unsigned alias_count;
};
/* A function a visible function table's handle calls, by name. */
struct mandarin_air_linked_function {
   const char *name;
   size_t name_bytes;
};
/* The sampler a constexpr sampler's state is: its 64-bit MTLResourceID. */
struct mandarin_air_constexpr_sampler {
   uint64_t state, id;
};

struct mandarin_air_buffer {
   unsigned argument;
   unsigned index; /* air.location_index; not an LLVM parameter byte offset. */
   unsigned address_space;
   enum mandarin_air_buffer_access access;
   unsigned type_size; /* Zero when the input omits this optional reflection. */
   unsigned type_alignment;
   /* An air.visible_function_table: read-only device memory of its 64-bit
    * entry count, then that many function handles. */
   bool function_table;
   /* A buffer array, metal::array_ref<device T *>: its count of buffers,
    * bound at consecutive indices from index, whose addresses the argument
    * points to in thread memory. Zero for one buffer. */
   unsigned length;
   bool array;
};


/* A function constant: an operand of !air.function_constants,
 * {ptr addrspace(2) @storage, !"type", !"name", i32 index[, i1 required]}, as
 * Metal.jl's library builder reads Apple's AIR. Functions load the constant
 * from its storage and test it with air.is_function_constant_defined. type
 * is its MSL spelling. Linked modules record whether functions require a
 * value; the constant is optional where they do not. */
struct mandarin_air_function_constant {
   const char *name, *type;
   size_t name_bytes, type_bytes;
   unsigned index;
   bool required;
};
#define AIR_MAX_FUNCTION_CONSTANTS 256u

struct mandarin_air_metadata;
/* A structure an argument points to or a member is, as its
 * air.struct_type_info reflects it; mandarin_air_layout_members visits its
 * members during the inspection's callback. */
struct mandarin_air_layout;

/* Borrowed callback views expire on callback return. Inspection validates LLVM,
 * module/entry ABI and metadata, not executable-body support, bindings, GPU
 * capability, or compiler provenance. Only actual air.kernel entries are
 * exposed; unsupported metadata/stages remain explicit. */
struct mandarin_air_inspection {
   const char *target;
   size_t target_bytes;
   /* The module's llvm.ident, its compiler's build identity; NULL when it
    * records none. */
   const char *ident;
   size_t ident_bytes;
   unsigned air_minor, language_major, language_minor;
   bool denorms_disable, fast_math;
   const struct mandarin_air_function_constant *function_constants;
   unsigned function_constant_count;
   unsigned commands; /* enum mandarin_air_command_use flags. */
   struct mandarin_air_metadata *metadata; /* Decodes layouts. */
};
/* What a module's functions do with indirect command buffers. */
enum mandarin_air_command_use {
   MANDARIN_AIR_COMMANDS_ENCODE = 1, /* Encode commands or read a buffer's size. */
   MANDARIN_AIR_COMMANDS_BARRIERS = 2, /* Set or copy a command's barrier. */
};
enum mandarin_air_primitive {
   MANDARIN_AIR_PRIMITIVE_UNKNOWN,
   MANDARIN_AIR_CHAR, MANDARIN_AIR_UCHAR, MANDARIN_AIR_SHORT, MANDARIN_AIR_USHORT,
   MANDARIN_AIR_INT, MANDARIN_AIR_UINT, MANDARIN_AIR_LONG, MANDARIN_AIR_ULONG, MANDARIN_AIR_FLOAT,
   MANDARIN_AIR_HALF,
};

/* MTLTextureType, as the texture's reflected type name spells it. */
enum mandarin_air_texture_type {
   MANDARIN_AIR_TEXTURE_1D = 1, MANDARIN_AIR_TEXTURE_1D_ARRAY,
   MANDARIN_AIR_TEXTURE_2D, MANDARIN_AIR_TEXTURE_2D_ARRAY,
   MANDARIN_AIR_TEXTURE_2D_MS, MANDARIN_AIR_TEXTURE_2D_MS_ARRAY,
   MANDARIN_AIR_TEXTURE_3D, MANDARIN_AIR_TEXTURE_CUBE, MANDARIN_AIR_TEXTURE_CUBE_ARRAY,
   MANDARIN_AIR_TEXTURE_BUFFER,
};
/* access::sample/read/write/read_write; the values are AIR's access operand. */
enum mandarin_air_texture_access {
   MANDARIN_AIR_TEXTURE_SAMPLE, MANDARIN_AIR_TEXTURE_READ, MANDARIN_AIR_TEXTURE_WRITE,
   MANDARIN_AIR_TEXTURE_READ_WRITE,
};
/* A [[texture(index)]] argument. depth marks the depth* types, whose texels
 * are one float. primitive is the component type: FLOAT, HALF, INT, UINT,
 * SHORT or USHORT. An array<texture, length> argument is length textures
 * from index; length is zero for one texture. */
struct mandarin_air_texture {
   unsigned argument, index, length;
   enum mandarin_air_texture_type type;
   enum mandarin_air_texture_access access;
   enum mandarin_air_primitive primitive;
   bool depth;
};
/* A [[sampler(index)]] argument, or length samplers from index for an
 * array<sampler, length> argument. */
struct mandarin_air_sampler {
   unsigned argument, index, length;
};
#define AIR_MAX_TEXTURES 128u
#define MANDARIN_AIR_ATTACHMENTS 8u
#define AIR_MAX_SAMPLERS 16u

/* Metal's builtin inputs. AIR names each after its MSL attribute,
 * "air.<attribute>"; each is an integer scalar or vector of up to three
 * 16- or 32-bit lanes, or front_facing's bool. */
enum mandarin_air_builtin {
   MANDARIN_AIR_BUILTIN_NONE,
   /* Kernels. */
   MANDARIN_AIR_THREAD_POSITION_IN_GRID,
   MANDARIN_AIR_THREAD_POSITION_IN_THREADGROUP,
   MANDARIN_AIR_THREADGROUP_POSITION_IN_GRID,
   MANDARIN_AIR_THREADS_PER_THREADGROUP,
   MANDARIN_AIR_DISPATCH_THREADS_PER_THREADGROUP,
   MANDARIN_AIR_THREADGROUPS_PER_GRID,
   MANDARIN_AIR_THREADS_PER_GRID,
   MANDARIN_AIR_THREAD_INDEX_IN_THREADGROUP,
   MANDARIN_AIR_SIMDGROUP_INDEX_IN_THREADGROUP,
   MANDARIN_AIR_SIMDGROUPS_PER_THREADGROUP,
   MANDARIN_AIR_DISPATCH_SIMDGROUPS_PER_THREADGROUP,
   MANDARIN_AIR_QUADGROUP_INDEX_IN_THREADGROUP,
   MANDARIN_AIR_QUADGROUPS_PER_THREADGROUP,
   MANDARIN_AIR_DISPATCH_QUADGROUPS_PER_THREADGROUP,
   /* A stage-in kernel's region. */
   MANDARIN_AIR_STAGE_IN_GRID_ORIGIN,
   MANDARIN_AIR_STAGE_IN_GRID_SIZE,
   /* Every stage. */
   MANDARIN_AIR_THREAD_INDEX_IN_SIMDGROUP,
   MANDARIN_AIR_THREADS_PER_SIMDGROUP,
   MANDARIN_AIR_THREAD_EXECUTION_WIDTH,
   MANDARIN_AIR_THREAD_INDEX_IN_QUADGROUP,
   /* Vertex functions; post-tessellation ones have patch IDs, not vertex
    * IDs. */
   MANDARIN_AIR_VERTEX_ID,
   MANDARIN_AIR_INSTANCE_ID,
   MANDARIN_AIR_BASE_VERTEX,
   MANDARIN_AIR_BASE_INSTANCE,
   MANDARIN_AIR_PATCH_ID,
   /* Vertex and fragment functions. */
   MANDARIN_AIR_AMPLIFICATION_ID,
   MANDARIN_AIR_AMPLIFICATION_COUNT,
   /* Fragment functions. */
   MANDARIN_AIR_FRONT_FACING,
   MANDARIN_AIR_SAMPLE_ID,
   MANDARIN_AIR_SAMPLE_MASK_IN,
   MANDARIN_AIR_PRIMITIVE_ID,
   MANDARIN_AIR_RENDER_TARGET_ARRAY_INDEX_IN,
   MANDARIN_AIR_VIEWPORT_ARRAY_INDEX_IN,
   MANDARIN_AIR_POINT_COORD, /* float2 */
   MANDARIN_AIR_BUILTIN_COUNT,
};

struct mandarin_air_argument_info {
   struct mandarin_air_buffer buffer;
   unsigned kind; /* 1=buffer, 2=builtin, 3=texture, 4=sampler, 5=stage-in, 6=imageblock. */
   enum mandarin_air_builtin builtin; /* kind 2 */
   unsigned location; /* kind 5: the attribute. */
   struct mandarin_air_texture texture; /* kind 3 */
   struct mandarin_air_sampler sampler; /* kind 4 */
   unsigned components;
   bool plain_buffer_type;
   bool argument_buffer; /* kind 1: an air.indirect_buffer. */
   const char *name, *type_name;
   size_t name_bytes, type_name_bytes;
   enum mandarin_air_primitive primitive;
   unsigned type_components; /* 1..4 only for known reflected builtin types. */
   bool used; /* Actual uses in this AIR module, not a final machine-code liveness claim. */
   bool absent; /* Its [[function_constant]] is false. */
   /* Its [[function_constant]] is unspecialized: absent, but in the
    * function's own reflection. */
   bool conditional;
   const struct mandarin_air_layout *layout; /* kind 1: the structure it points to, or NULL. */
};
struct mandarin_air_entry {
   const char *name;
   size_t name_bytes;
   unsigned argument_count;
   const struct mandarin_air_argument_info *arguments;
   /* Whether plain-resource reflection covers every argument; library
    * assembly refuses the entry otherwise. */
   bool reflection_complete;
   unsigned max_threads; /* air.max_work_group_size, or zero when undeclared. */
   /* The threadgroup globals the entry uses, in module order, each placed at
    * its alignment. */
   uint64_t threadgroup_bytes;
   /* The bytes of each element of its explicit imageblock, or zero. */
   unsigned imageblock_bytes;
};
typedef bool (*mandarin_air_visit_entry)(const struct mandarin_air_inspection *,
                                     const struct mandarin_air_entry *, void *);
bool mandarin_air_inspect(const void *bitcode, size_t size, const struct mandarin_air_constants *constants,
                       unsigned max_entries,
                       mandarin_air_visit_entry visit, void *data,
                       struct mandarin_air_error *error);
/* Additive render-only descriptor API. These enums are neither MTLFunctionType
 * nor MTLB TYPE values. Every string/array is borrowed through callback return.
 * This validates selected entry ABI/reflection, not body execution or hardware.
 * Legacy mandarin_air_inspect continues its original compute-only acceptance. */
/* Object and mesh functions are compute-like: they take kernel builtins,
 * threadgroup memory and barriers. A visible function is no stage: its
 * inspection visits an empty entry with the module's facts. */
enum mandarin_air_stage {
   MANDARIN_AIR_VERTEX = 1, MANDARIN_AIR_FRAGMENT, MANDARIN_AIR_OBJECT, MANDARIN_AIR_MESH, MANDARIN_AIR_VISIBLE,
};
enum mandarin_air_stage_semantic {
   MANDARIN_AIR_STAGE_BUFFER = 1, MANDARIN_AIR_STAGE_BUILTIN, MANDARIN_AIR_POSITION,
   MANDARIN_AIR_VARYING, MANDARIN_AIR_RENDER_TARGET, MANDARIN_AIR_STAGE_TEXTURE,
   MANDARIN_AIR_STAGE_SAMPLER,
   /* A stage-in attribute at location; a post-tessellation vertex
    * function's per-patch one. */
   MANDARIN_AIR_VERTEX_INPUT,
   /* A post-tessellation vertex function's patch_control_point<T>: its
    * members are the attributes of each control point. */
   MANDARIN_AIR_CONTROL_POINTS,
   MANDARIN_AIR_POSITION_IN_PATCH, /* The tessellated vertex's float2 or float3. */
   /* A [[color(location)]] input: the render target's texel under the
    * fragment. */
   MANDARIN_AIR_ATTACHMENT,
   /* A fragment's barycentric_coord: float to float3, interpolated and
    * sampled as qualified. */
   MANDARIN_AIR_BARYCENTRIC,
   /* Object and mesh inputs: the object payload, a mesh function's mesh and
    * an object function's mesh grid properties. */
   MANDARIN_AIR_PAYLOAD, MANDARIN_AIR_MESH_OUTPUT, MANDARIN_AIR_MESH_GRID,
   /* Vertex and mesh outputs. */
   MANDARIN_AIR_POINT_SIZE, MANDARIN_AIR_LAYER, MANDARIN_AIR_VIEWPORT,
   MANDARIN_AIR_CLIP_DISTANCE, /* A [clip_distances x float] leaf. */
   MANDARIN_AIR_MESH_PRIMITIVE_ID, /* A mesh primitive's primitive ID. */
   MANDARIN_AIR_PRIMITIVE_CULLED, /* A mesh primitive's bool [[primitive_culled]]. */
   /* Fragment outputs. */
   MANDARIN_AIR_DEPTH, MANDARIN_AIR_SAMPLE_MASK, MANDARIN_AIR_STENCIL,
   /* A fragment's [[imageblock_data]] input or output: a struct of its
    * pixel's explicit imageblock data. */
   MANDARIN_AIR_IMAGEBLOCK_DATA,
};
enum mandarin_air_interpolation {
   MANDARIN_AIR_INTERPOLATION_NONE, MANDARIN_AIR_PERSPECTIVE,
   MANDARIN_AIR_NO_PERSPECTIVE, MANDARIN_AIR_FLAT,
};
/* Where an interpolated fragment input is sampled. */
enum mandarin_air_sampling {
   MANDARIN_AIR_SAMPLING_NONE, MANDARIN_AIR_CENTER, MANDARIN_AIR_CENTROID, MANDARIN_AIR_SAMPLE,
};
/* A depth output's air.depth_qualifier. */
enum mandarin_air_depth_qualifier {
   MANDARIN_AIR_DEPTH_ANY, MANDARIN_AIR_DEPTH_GREATER, MANDARIN_AIR_DEPTH_LESS,
};
struct mandarin_air_struct_member {
   unsigned offset, size;
   enum mandarin_air_primitive primitive;
   unsigned components;
   const char *name, *type_name;
   size_t name_bytes, type_name_bytes;
   /* A control point member's stage-in attribute, and whether the function
    * never reads it. */
   unsigned location;
   bool unused;
};
struct mandarin_air_stage_io {
   enum mandarin_air_stage_semantic semantic;
   unsigned argument; /* LLVM argument or ordered return leaf, as applicable. */
   struct mandarin_air_buffer buffer; /* Only STAGE_BUFFER; AS2 remains readonly. */
   struct mandarin_air_texture texture; /* Only STAGE_TEXTURE. */
   struct mandarin_air_sampler sampler; /* Only STAGE_SAMPLER. */
   enum mandarin_air_builtin builtin; /* Only STAGE_BUILTIN. */
   enum mandarin_air_primitive primitive;
   unsigned components;
   enum mandarin_air_interpolation interpolation;
   enum mandarin_air_sampling sampling;
   enum mandarin_air_depth_qualifier depth; /* Only DEPTH. */
   bool used, invariant;
   bool absent; /* An argument or output whose [[function_constant]] is false. */
   bool conditional; /* An argument absent until its [[function_constant]] is known. */
   bool argument_buffer; /* Only STAGE_BUFFER: an air.indirect_buffer. */
   /* A VARYING the function interpolates itself, an interpolant<T, P>: its
    * argument is an opaque pointer the air.interpolate_* calls read, and it
    * has no sampling qualifier. */
   bool interpolant;
   /* A mesh output each primitive has, rather than each vertex; a fragment
    * input of one. */
   bool per_primitive;
   /* RENDER_TARGET attachment and dual-source index; VERTEX_INPUT attribute;
    * the data index of a mesh VARYING. */
   unsigned location, index;
   unsigned clip_distances; /* Only CLIP_DISTANCE: 1 to AIR_MAX_CLIP_DISTANCES. */
   const char *name, *type_name, *identifier;
   size_t name_bytes, type_name_bytes, identifier_bytes;
   unsigned member_count;
   const struct mandarin_air_struct_member *members;
   /* STAGE_BUFFER and PAYLOAD: the structure it points to, or NULL. */
   const struct mandarin_air_layout *layout;
};
/* The primitives a mesh function outputs. */
enum mandarin_air_topology { MANDARIN_AIR_POINTS = 1, MANDARIN_AIR_LINES, MANDARIN_AIR_TRIANGLES };
/* The patch a post-tessellation vertex function's [[patch]] names. */
enum mandarin_air_patch { MANDARIN_AIR_PATCH_NONE, MANDARIN_AIR_PATCH_TRIANGLE, MANDARIN_AIR_PATCH_QUAD };
struct mandarin_air_stage_entry {
   enum mandarin_air_stage stage;
   bool framebuffer_fetch_present, framebuffer_fetch_enabled; /* Compile option, never a fetch operation. */
   const char *name;
   size_t name_bytes;
   unsigned input_count, output_count;
   const struct mandarin_air_stage_io *inputs, *outputs;
   /* An object or mesh function's air.max_work_group_size, an object
    * function's air.max_mesh_work_groups; zero when undeclared. Kernels
    * reflect theirs as mandarin_air_entry's. */
   unsigned max_threads, max_mesh_threadgroups;
   /* A mesh function's vertex and primitive capacities and topology. Its
    * outputs are its mesh's vertex and primitive data. */
   unsigned max_vertices, max_primitives;
   enum mandarin_air_topology topology;
   /* A post-tessellation vertex function's patch and its control points,
    * zero when it does not declare them. */
   enum mandarin_air_patch patch;
   unsigned patch_control_points;
   /* As a kernel's mandarin_air_entry; a fragment function that calls
    * air.discard_fragment. */
   uint64_t threadgroup_bytes;
   bool discards;
   /* A fragment function's [[early_fragment_tests]], and a [[sample_mask]]
    * input's post_depth_coverage. */
   bool early_fragment_tests, post_depth_coverage;
   /* A fragment function with a buffer or texture argument in a
    * [[raster_order_group]]: its accesses follow those of the overlapping
    * fragments before it. */
   bool raster_ordered;
   /* The bytes of each sample of a fragment function's [[imageblock_data]]
    * input and output, zero without either. */
   unsigned imageblock_bytes;
};
typedef bool (*mandarin_air_visit_stage)(const struct mandarin_air_inspection *,
                                     const struct mandarin_air_stage_entry *, void *);
bool mandarin_air_inspect_stage(const void *, size_t, const struct mandarin_air_constants *,
                             const char *entry,
                             enum mandarin_air_stage, mandarin_air_visit_stage, void *,
                             struct mandarin_air_error *);
/* Looks up the entry's stage on the module being inspected. Zero names
 * air.kernel, whose visitor still receives every validated kernel. */
bool mandarin_air_inspect_entry(const void *, size_t, const struct mandarin_air_constants *,
                             const char *entry, unsigned *stage, mandarin_air_visit_entry,
                             mandarin_air_visit_stage, void *, struct mandarin_air_error *);
/* Calls visit with each function the entry lists name and its stage,
 * zero for air.kernel, until it refuses one. */
typedef bool (*mandarin_air_visit_function)(void *, const char *name, size_t name_bytes,
                                         unsigned stage);
bool mandarin_air_functions(const void *, size_t, mandarin_air_visit_function, void *,
                         struct mandarin_air_error *);
/* Calls visit, with stage zero, with each function a dynamic library of the
 * module exports: every definition of default visibility and external
 * linkage the entry lists do not name, until it refuses one. */
bool mandarin_air_exports(const void *, size_t, mandarin_air_visit_function, void *,
                       struct mandarin_air_error *);
/* A visible function a stitched function calls, the module defining it and
 * the function constant values it was made with. A function with values is
 * called by the name mandarin_air_specialized_name gives it, which linking the
 * module with those values resolves. */
struct mandarin_air_stitch_source {
   const void *bitcode;
   size_t size;
   const char *name;
   const struct mandarin_air_constant_value *constants;
   unsigned constant_count;
};
/* The name another module calls `name` of a module specialized with
 * `values` by: "<name>.mandarin.values<hash of the values>", the same for the
 * same values in any order. False if it does not fit in `size` bytes. */
bool mandarin_air_specialized_name(const char *name, size_t name_bytes,
                                const struct mandarin_air_constant_value *values, unsigned count,
                                char *out, size_t size);
#define MANDARIN_AIR_STITCH_INPUT UINT32_MAX
#define MANDARIN_AIR_STITCH_BUILTIN (UINT32_MAX - 1)
#define MANDARIN_AIR_STITCH_BUFFER_ADDRESS (UINT32_MAX - 2)
#define MANDARIN_AIR_STITCH_EARLY_RETURN (UINT32_MAX - 3)
#define MANDARIN_AIR_STITCH_TEXTURE (UINT32_MAX - 4)
#define MANDARIN_AIR_STITCH_SAMPLER (UINT32_MAX - 5)
#define MANDARIN_AIR_STITCH_THREADGROUP (UINT32_MAX - 6)
/* A node's function below which it calls one. */
#define MANDARIN_AIR_STITCH_CALLS MANDARIN_AIR_STITCH_THREADGROUP
#define MANDARIN_AIR_STITCH_NO_OUTPUT UINT32_MAX
/* The builtins a stitched node reads, as MANDARIN_AIR_STITCH_BUILTIN's `input`. */
enum mandarin_air_stitch_builtin {
   MANDARIN_AIR_STITCH_THREAD_POSITION_IN_GRID = 1,
   MANDARIN_AIR_STITCH_THREAD_POSITION_IN_THREADGROUP = 2,
};
/* The function a stitched kernel calls for a builtin: it takes nothing and
 * returns the builtin as the type of the parameter it feeds, which the
 * kernel's translation supplies. */
#define MANDARIN_AIR_STITCH_THREAD_POSITION_IN_GRID_NAME "mandarin.thread_position_in_grid"
#define MANDARIN_AIR_STITCH_THREAD_POSITION_IN_THREADGROUP_NAME "mandarin.thread_position_in_threadgroup"
/* The functions a stitched kernel calls for the address of the buffer it
 * binds at a constant index, which the kernel's translation answers:
 * `name.pN`, ptr addrspace(N) (i32 index) for device (1) or constant (2)
 * memory. */
#define MANDARIN_AIR_STITCH_BUFFER_ADDRESS_NAME "mandarin.buffer_address"
/* Likewise the texture, sampler and threadgroup memory bound at a constant
 * index: ptr addrspace(1), ptr addrspace(2) and ptr addrspace(3), each
 * (i32 index). */
#define MANDARIN_AIR_STITCH_TEXTURE_NAME "mandarin.texture"
#define MANDARIN_AIR_STITCH_SAMPLER_NAME "mandarin.sampler"
#define MANDARIN_AIR_STITCH_THREADGROUP_NAME "mandarin.threadgroup"
/* A texture read's metadata, of this kind, describes the texture as the
 * texture calls of the parameters it feeds do: !{i32 type, i32 access,
 * i32 primitive, i1 depth}, of enum mandarin_air_texture_type,
 * mandarin_air_texture_access and mandarin_air_primitive. Without it no texture
 * call takes the texture. A stitched kernel's reflection lists the
 * resources its reads bind. */
#define MANDARIN_AIR_STITCH_TEXTURE_METADATA "mandarin.texture"
/* A node of a stitched function: an input, argument `input` of the function;
 * a builtin, `input` of enum mandarin_air_stitch_builtin; a buffer address,
 * `offset` bytes into the buffer bound at `input`, or with `dereference` the
 * value there, as the parameter it feeds takes either; a texture, sampler or
 * threadgroup memory, the one bound at `input`; an early return,
 * taken when earlier call node `input` returns nonzero, of what the earlier
 * call its one argument names returns, or of nothing from a function with no
 * output; or a call of source `function` on the values of earlier nodes. */
struct mandarin_air_stitch_node {
   uint32_t function, input;
   const uint32_t *arguments;
   uint32_t argument_count;
   bool dereference;
   uint64_t offset;
};
/* A graph is a visible function's, whose inputs are its arguments, or with
 * `kernel` a kernel's, which takes and returns nothing and whose builtins and
 * bound resources are the only nodes either kind does not share. */
struct mandarin_air_stitch_graph {
   const char *name;
   const struct mandarin_air_stitch_node *nodes;
   uint32_t node_count;
   uint32_t output; /* The node whose result it returns. */
   bool kernel;
};
/* Calls visit with the bitcode of a module of the graphs: air_stitch.c. */
typedef void (*mandarin_air_visit_bytes)(void *, const void *, size_t);
bool mandarin_air_stitch(const struct mandarin_air_stitch_source *, unsigned,
                      const struct mandarin_air_stitch_graph *, unsigned, mandarin_air_visit_bytes,
                      void *, struct mandarin_air_error *);
/* A module's constexpr sampler states, AIR_MAX_SAMPLER_STATES at most, as
 * mandarin_air_metadata_sampler_states lists them. */
#define AIR_MAX_SAMPLER_STATES AIR_MAX_METADATA_OPERANDS
bool mandarin_air_sampler_states(const void *, size_t, uint64_t *states, unsigned *count,
                              struct mandarin_air_error *);

enum mandarin_air_field_kind {
   MANDARIN_AIR_FIELD_DATA, /* Inline constant data. */
   MANDARIN_AIR_FIELD_BUFFER, /* A device or constant buffer's address. */
   MANDARIN_AIR_FIELD_ARGUMENTS, /* A nested argument buffer's address. */
   MANDARIN_AIR_FIELD_TEXTURE, /* A texture's 64-bit MTLResourceID. */
   MANDARIN_AIR_FIELD_SAMPLER, /* A sampler's 64-bit MTLResourceID. */
   /* An indirect command buffer's or a pipeline state's 64-bit
    * gpuResourceID, which only AIR's command functions use. */
   MANDARIN_AIR_FIELD_COMMANDS,
   MANDARIN_AIR_FIELD_RENDER_PIPELINE,
   MANDARIN_AIR_FIELD_COMPUTE_PIPELINE,
   /* A visible function table's address, as a table argument binds it. */
   MANDARIN_AIR_FIELD_FUNCTION_TABLE,
};
/* A member of a layout: its offset, the bytes of one element, its element
 * count (zero for one), and its MSL type spelling and name. layout is the
 * structure the member is, or a nested argument buffer's, which it points
 * to. An argument buffer's members are arguments: each holds count
 * resources of kind from [[id]] id, and a buffer's or texture's descriptor
 * as a top-level argument of its kind spells it; an inlined structure's id
 * is its first member's. */
struct mandarin_air_layout_member {
   unsigned offset, size, elements, count;
   const char *name, *type_name;
   size_t name_bytes, type_name_bytes;
   const struct mandarin_air_layout *layout;
   bool argument;
   enum mandarin_air_field_kind kind;
   unsigned id;
   struct mandarin_air_buffer buffer;
   struct mandarin_air_texture texture;
};
typedef bool (*mandarin_air_visit_member)(const struct mandarin_air_layout_member *, void *);
/* Visits layout's members in increasing offsets, during the callback of the
 * inspection that gave the layout; false when a member is malformed or the
 * visitor refuses one. */
bool mandarin_air_layout_members(const struct mandarin_air_inspection *, const struct mandarin_air_layout *,
                              mandarin_air_visit_member, void *);

/* One validated VS/FS varying map. Identifiers borrow from the supplied entry
 * descriptors; caller must own/copy those strings beyond inspector callbacks.
 * Location is relative to NIR VARYING_SLOT_VAR0, not a hardware register.
 * Exact opaque identifier/type matching, bounded by explicit target IO slots;
 * no source-name/hash exceptions or invented interpolation. Failure preserves
 * rows/count. Successful rows must remain live through stage translation. These
 * same-process values require readable UTF-8 identifiers with exact byte extents;
 * duplicate IDs/locations/types and target slot limits are checked before effects. */
struct mandarin_air_varying_slot {
   const char *identifier;
   size_t identifier_bytes;
   enum mandarin_air_primitive primitive;
   unsigned components, location;
   bool per_primitive; /* Mesh primitive data rather than vertex data. */
};
bool mandarin_air_link_stage_io(const struct mandarin_air_stage_entry *vertex,
                             const struct mandarin_air_stage_entry *fragment,
                             unsigned max_slots, struct mandarin_air_varying_slot *rows,
                             unsigned capacity, unsigned *count,
                             struct mandarin_air_error *);

/* Compiler implementation only. Ordinary metadata consumers need no LLVM or
 * NIR headers and receive no LLVM objects. Define before the first include. */
#ifdef MANDARIN_AIR_METADATA_INTERNAL
#include "llvm-c/Core.h"
#include "llvm-c/Target.h"
/* Shared decoder state, borrowed from the caller's real LLVM module. No NIR,
 * resource mapping or GPU/Metal object is created by metadata inspection. */
struct mandarin_air_metadata {
   LLVMModuleRef module;
   LLVMTargetDataRef layout;
   struct mandarin_air_error *error;
   unsigned air_major, air_minor, language_major, language_minor;
   unsigned max_device_buffers, max_threadgroup_buffers, max_constant_buffers;
   bool render; /* Additive decoder mode; legacy compute remains false. */
   bool framebuffer_fetch_present, framebuffer_fetch_enabled;
   bool denorms_disable, fast_math;
   bool unoptimized; /* A function was built to stay as written. */
   /* The module's one llvm.ident string, which qualified profiles name, or
    * NULL; captured by validation, before linking adds others. */
   const char *ident;
   unsigned ident_bytes;
   /* Whether air.static_init constructors compute program-scope constants:
    * AS2 globals they store, which are constant data once translation has
    * evaluated them. */
   bool constructed;
};

/* Whether a and b hold the same values: equal, or structs and arrays whose
 * elements do (air_stitch.c). */
bool mandarin_air_isomorphic(LLVMContextRef context, LLVMTypeRef a, LLVMTypeRef b);
/* `value` as `to`, a type of the same layout: itself, or for structs and
 * arrays of the same shape, its elements each converted; NULL otherwise. */
LLVMValueRef mandarin_air_convert_layout(LLVMBuilderRef builder, LLVMValueRef value, LLVMTypeRef to);
bool mandarin_air_md_string(LLVMValueRef value, const char *expected);
bool mandarin_air_md_uint(LLVMValueRef value, unsigned *number);
/* Whether only os_log's calls read a value: its object or a string, which
 * calls take as constants and no function reaches at run time. */
bool mandarin_air_log_only(LLVMValueRef value);
bool mandarin_air_md_node(struct mandarin_air_metadata *m, LLVMValueRef node,
                       LLVMValueRef *operands, unsigned *count);
bool mandarin_air_named_md(struct mandarin_air_metadata *m, const char *name,
                        LLVMValueRef *operands, unsigned *count);
/* The operands of a module-wide named list (air.kernel, air.vertex,
 * air.visible, ...), up to AIR_MAX_LISTED: in `small` when they fit, else
 * in memory mandarin_air_list_release frees. */
struct mandarin_air_list {
   LLVMValueRef *nodes;
   unsigned count;
   LLVMValueRef small[8];
};
bool mandarin_air_named_list(struct mandarin_air_metadata *m, const char *name,
                          struct mandarin_air_list *list);
void mandarin_air_list_release(struct mandarin_air_list *list);
/* Whether a triple names the module's AIR version; linked libraries of AIR 2.0
 * and older name none. */
bool mandarin_air_metadata_target(const struct mandarin_air_metadata *t, const char *target);
bool mandarin_air_metadata_layout(struct mandarin_air_metadata *m);
bool mandarin_air_metadata_validate(struct mandarin_air_metadata *m);
/* The module's function constants and, when storage is not NULL, the global
 * each is stored in: an AS2 scalar or 2-4 lane vector of integers, half or
 * float, which specialization defines. Indices, names and storage are unique. */
bool mandarin_air_metadata_function_constants(struct mandarin_air_metadata *m,
                                           struct mandarin_air_function_constant *constants,
                                           LLVMValueRef *storage, unsigned *count);
/* Whether global stores a function constant. */
bool mandarin_air_metadata_is_function_constant(struct mandarin_air_metadata *m, LLVMValueRef global);
/* The module's constexpr samplers: each operand of !air.sampler_states names
 * an internal AS2 constant [2 x i64] global, which texture calls take as
 * their sampler, holding Apple's encoding of the sampler's state. The second
 * word is zero; states[i] is the first, metal/sampler.rs decodes it. Each
 * global is listed once. */
bool mandarin_air_metadata_sampler_states(struct mandarin_air_metadata *m, LLVMValueRef *globals,
                                       uint64_t *states, unsigned *count);
/* The state of global when it is a validated module's constexpr sampler. */
bool mandarin_air_metadata_sampler_state(struct mandarin_air_metadata *m, LLVMValueRef global,
                                      uint64_t *state);
/* One LLVM-only storage validator shared by conservative reflection and NIR.
 * These describe the qualified ABI, not compiler provenance or GPU limits.
 * No shared storage is allocated here; only actually used globals are lowered
 * by the selected entry's original NIR path. Errors use m->error; observational
 * consumers must supply their own local error state. */
bool mandarin_air_metadata_shared_profile(struct mandarin_air_metadata *m);
/* A module global: threadgroup memory, or constant data with an initializer. */
struct mandarin_air_global {
   bool constant;
   uint64_t size;
   unsigned alignment;
};
bool mandarin_air_metadata_global(struct mandarin_air_metadata *m, LLVMValueRef global,
                               struct mandarin_air_global *info);
/* Validates every global but function constants' storage, the constructor
 * list and llvm.used or llvm.compiler.used, which only keep globals from the
 * optimizer; `threadgroup` reports any threadgroup memory. */
bool mandarin_air_metadata_globals(struct mandarin_air_metadata *m, bool *threadgroup);
/* llvm.global_ctors when it lists only air.static_init functions, which
 * compute the program-scope constants derived from function constants; NULL
 * otherwise. */
LLVMValueRef mandarin_air_metadata_constructors(LLVMModuleRef module);
/* A global air.static_init constructors may compute: an internal AS2 global
 * with an initializer they replace. */
bool mandarin_air_metadata_constructed(LLVMValueRef global);

/* An argument buffer's fields: kernel->fields[first, first + count), in
 * increasing offsets, of a structure of size bytes, through arrays of
 * which pointers to it step. */
struct mandarin_air_fields {
   unsigned first, count, size;
};
/* One argument of an argument buffer: count elements filling size bytes at
 * offset. Addresses and resource IDs are aligned 8-byte elements. The
 * descriptors' argument is the argument buffer's top-level argument and
 * their index the field's [[id]]. */
struct mandarin_air_field {
   enum mandarin_air_field_kind kind;
   unsigned offset, size, count;
   struct mandarin_air_buffer buffer; /* Buffers and argument buffers. */
   struct mandarin_air_fields arguments; /* An argument buffer's fields. */
   struct mandarin_air_texture texture;
   struct mandarin_air_sampler sampler;
};
#define AIR_MAX_FIELDS 128u
#define AIR_MAX_ARGUMENT_BUFFER_DEPTH 8u

struct mandarin_air_argument {
   LLVMValueRef value; /* Borrowed, decoder/compiler internal only. */
   LLVMValueRef layout; /* Its air.struct_type_info, or NULL. */
   struct mandarin_air_buffer buffer;
   struct mandarin_air_texture texture;
   struct mandarin_air_sampler sampler;
   bool is_buffer, is_texture, is_sampler;
   /* A buffer argument that is an argument buffer: these are its fields. */
   bool is_argument_buffer;
   struct mandarin_air_fields fields;
   /* Object and mesh inputs; the payload's buffer holds its size, alignment
    * and access. */
   bool is_payload, is_mesh, is_mesh_grid;
   /* A kernel's imageblock: explicit, whose size the kernel holds, or
    * implicit, a tile function's color attachments. */
   bool is_imageblock, implicit_imageblock;
   /* A stage-in attribute at location: a kernel's air.stage_in. */
   bool is_stage_in;
   unsigned location;
   enum mandarin_air_builtin builtin; /* Otherwise a builtin input. */
   unsigned components; /* The builtin's lanes. */
   bool plain_buffer_type; /* Reflected MSL builtin scalar/vector, not a struct. */
   const char *name, *type_name;
   size_t name_bytes, type_name_bytes;
   enum mandarin_air_primitive primitive;
   unsigned type_components;
   bool used;
   /* Its [[function_constant]] is false: it has no binding, and its index
    * is another argument's to take. */
   bool absent;
   /* Absent only because its [[function_constant]] is not yet known. */
   bool conditional;
};
struct mandarin_air_kernel {
   unsigned count, field_count;
   unsigned max_threads; /* A kernel's air.max_work_group_size, or zero. */
   /* The bytes of each element of a kernel's explicit imageblock, or zero
    * for a kernel without one. */
   unsigned imageblock_size;
   /* It has an implicit imageblock: a tile function's color attachments.
    * A kernel takes at most one imageblock of each layout. */
   bool implicit_imageblock;
   struct mandarin_air_argument arguments[AIR_MAX_ARGUMENTS];
   struct mandarin_air_field fields[AIR_MAX_FIELDS];
};
bool mandarin_air_metadata_kernel(struct mandarin_air_metadata *m, LLVMValueRef fn,
                               struct mandarin_air_kernel *kernel);
struct mandarin_air_render {
   struct mandarin_air_stage_entry entry;
   struct mandarin_air_stage_io inputs[AIR_MAX_ARGUMENTS], outputs[AIR_MAX_ARGUMENTS];
   struct mandarin_air_struct_member members[AIR_MAX_ARGUMENTS];
   unsigned member_count;
   struct mandarin_air_kernel arguments;
   /* A post-tessellation vertex function's control point fetch. */
   LLVMValueRef control_point_function;
};
bool mandarin_air_metadata_stage(struct mandarin_air_metadata *, LLVMValueRef,
                              enum mandarin_air_stage, struct mandarin_air_render *);
bool mandarin_air_metadata_stage_map(struct mandarin_air_metadata *, const struct mandarin_air_render *,
                                 const struct mandarin_air_varying_slot *, unsigned count, unsigned max_slots);
/* Whether type is an output's reflected scalar or vector type. */
bool mandarin_air_metadata_output_type(const struct mandarin_air_stage_io *io, LLVMTypeRef type);


#endif
#ifdef __cplusplus
}
#endif
#endif
