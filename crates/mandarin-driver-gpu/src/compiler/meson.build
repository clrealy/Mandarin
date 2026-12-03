# SPDX-License-Identifier: GPL-2.0-or-later
# These executables exercise the real compiler and its complete link closure.
# They do not open a device, submit GPU work, or expose a Metal device.
# Hosted source compilation is independent of Mesa and the physical backend.
# Resolve matching Apple LLVM functions dynamically; never link host LLVM here.
# Mandarin links unchanged upstream sources and archives whose unused functions
# reach device and OS services it does not provide; the linker drops them.
#
# `cargo xtask gpu compilers` builds every target defined here and runs every
# test in suite 'mandarin'. Tests also in 'mandarin-air-input' compile a raw AIR
# input given as --input FILE --entry NAME --fp-profile NAME; tests in
# 'mandarin-owned-air' accept the owned compilers' threadgroup input modes.
cc = meson.get_compiler('c')
cpp = meson.get_compiler('cpp')

# Mesa's targets and include directories, and its source tree for the few
# unchanged sources and generators Mandarin builds itself. Meson keeps a
# subproject's files to the subproject, so those are named through the
# submodule rather than `subprojects/mesa`.
mesa_src = third_party / 'mesa/src'
# LLVM's C API headers, with Mandarin's statement of the build configuration
# they include.
llvm_include = include_directories('llvm/include', third_party / 'llvm/llvm/include')
inc_gpu = include_directories('..')
foreach name : ['inc_include', 'inc_src', 'idep_mesautil', 'idep_nir',
                'idep_nir_headers', 'dep_thread', 'dep_dl', 'dep_m', 'prog_python']
  set_variable(name, mesa.get_variable(name))
endforeach
if with_nvidia
  foreach name : ['_libnak_rs', 'idep_nak', 'idep_nil']
    set_variable(name, mesa.get_variable(name))
  endforeach
  nvidia_headers = include_directories(mesa_src / 'nouveau/headers',
                                       mesa_src / 'nouveau/headers/nvidia/classes')
  # The compute classes' generated push-buffer headers.
  nv_classes = mesa.get_variable('nv_classes')
  mandarin_nvidia_compute_headers = []
  foreach i : range(nv_classes.length())
    if ['cla0c0', 'clc6c0'].contains(nv_classes[i])
      mandarin_nvidia_compute_headers += mesa.get_variable('cl_generated')[i][0]
    endif
  endforeach
endif
if with_amd
  foreach name : ['inc_amd', 'inc_amd_common', 'inc_gallium', 'idep_aco',
                  'idep_amd_generated_headers', 'libamd_common', 'cpp_args_addrlib',
                  'no_override_init_args']
    set_variable(name, mesa.get_variable(name))
  endforeach
  if with_amd_llvm
    libamd_common_llvm = mesa.get_variable('libamd_common_llvm')
  endif
endif
if with_intel
  foreach name : ['inc_intel', 'inc_gallium', 'idep_intel_compiler_brw',
                  'idep_intel_compiler_elk', 'idep_intel_compiler_gen',
                  'idep_intel_dev', 'idep_genxml', 'libisl', 'gen_pack_header_deps']
    set_variable(name, mesa.get_variable(name))
  endforeach
  intel_genxml = mesa_src / 'intel/genxml'
endif

# Code that owns no Mesa state also passes these.
mandarin_strict_args = ['-Wall', '-Wextra', '-Wconversion']
mandarin_sections = cc.get_supported_arguments(['-ffunction-sections', '/Gy'])
mandarin_dead_strip = cpp.get_supported_link_arguments(
  ['-Wl,-dead_strip', '-Wl,--gc-sections', '/OPT:REF'])
# NAK reads its frontend's constant-buffer layout from globals NVK defines;
# Mandarin defines its own.
if with_nvidia
  mandarin_nak = [_libnak_rs, static_library(
    'mandarin_nak_layout',
    '../nvidia/hosted/nak_layout.c',
    include_directories : [inc_include, inc_src, inc_gpu],
    dependencies : [idep_nak, idep_nir_headers],
  )]
endif
# With LLVM, ACO disassembles through the AMD LLVM helpers.
mandarin_aco_links = []
if with_amd_llvm
  mandarin_aco_links = [libamd_common_llvm]
endif

mandarin_apple_source = static_library(
  'mandarin_apple_source',
  'apple_source.c',
  include_directories : llvm_include,
  dependencies : [dep_thread, dep_dl],
  c_args : mandarin_strict_args,
)
mandarin_apple_source_test = executable(
  'mandarin_apple_source_test',
  'tests/apple_source.c',
  link_with : mandarin_apple_source,
  dependencies : [dep_thread, dep_dl],
  c_args : mandarin_strict_args,
)
test('mandarin_apple_source', mandarin_apple_source_test, suite : 'mandarin')

# Buffer view/value planning owns no LLVM, NIR, Vulkan handles or driver state.
mandarin_vulkan_buffer_values = static_library(
  'mandarin_vulkan_buffer_values',
  'vulkan_buffers.c',
  c_args : mandarin_strict_args,
)
mandarin_vulkan_buffer_values_test = executable(
  'mandarin_vulkan_buffer_values_test',
  'vulkan_buffers.c',
  c_args : mandarin_strict_args + ['-DMANDARIN_VULKAN_BUFFER_TEST'],
)
test('mandarin_vulkan_buffer_values', mandarin_vulkan_buffer_values_test, suite : 'mandarin')

# Value normalization owns no LLVM, NIR or driver state.
mandarin_metal_threadgroup = static_library(
  'mandarin_metal_threadgroup',
  'threadgroup.c',
  c_args : mandarin_strict_args,
)
mandarin_threadgroup_test = executable(
  'mandarin_threadgroup_test',
  'tests/threadgroup.c',
  link_with : mandarin_metal_threadgroup,
  c_args : mandarin_strict_args,
)
test('mandarin_threadgroup', mandarin_threadgroup_test, suite : 'mandarin')

# The Metal device's binding ABI and internal kernels own NIR only.
mandarin_metal_abi = static_library(
  'mandarin_metal_abi',
  'metal_abi.c',
  include_directories : [inc_include, inc_src, inc_gpu],
  dependencies : [idep_nir, idep_mesautil],
)
mandarin_metal_abi_test = executable(
  'mandarin_metal_abi_test',
  'tests/metal_abi.c',
  include_directories : [inc_include, inc_src, inc_gpu],
  dependencies : [idep_nir, idep_mesautil],
  link_with : mandarin_metal_abi,
)
test('mandarin_metal_abi', mandarin_metal_abi_test, suite : 'mandarin')
mandarin_metal_blocks_test = executable(
  'mandarin_metal_blocks_test',
  'tests/metal_blocks.c',
  'tests/astc_reference.cpp',
  include_directories : [inc_include, inc_src, inc_gpu],
  dependencies : [idep_nir, idep_mesautil],
  link_with : mandarin_metal_abi,
)
test('mandarin_metal_blocks', mandarin_metal_blocks_test, suite : 'mandarin')
if with_nvidia
  mandarin_metal_abi_nak_test = executable(
    'mandarin_metal_abi_nak_test',
    'tests/metal_abi_nak.c',
    include_directories : [inc_include, inc_src, inc_gpu],
    dependencies : [idep_nir, idep_mesautil, idep_nak],
    link_with : [mandarin_metal_abi, mandarin_nak],
  )
  test('mandarin_metal_abi_nak', mandarin_metal_abi_nak_test, suite : 'mandarin')
endif

if with_amd_llvm
  mandarin_amd_llvm_float = static_library(
    'mandarin_amd_llvm_float',
    '../amd/hosted/llvm_float.c',
    include_directories : [inc_include, inc_src, inc_gpu, inc_amd, inc_amd_common],
    dependencies : [idep_nir, idep_mesautil, dep_llvm, idep_amd_generated_headers],
  )
  mandarin_amd_llvm_float_test = executable(
    'mandarin_amd_llvm_float_test',
    '../amd/tests/llvm_float.c',
    include_directories : [inc_include, inc_src, inc_gpu, inc_amd, inc_amd_common],
    dependencies : [idep_nir, idep_mesautil, dep_llvm, idep_amd_generated_headers],
    link_with : [mandarin_amd_llvm_float],
  )
  test('mandarin_amd_llvm_float', mandarin_amd_llvm_float_test, suite : 'mandarin')
endif

mandarin_air_llvm = get_option('air-llvm-library')
if mandarin_air_llvm != ''
  if not ['darwin', 'linux'].contains(host_machine.system())
    error('The AIR compiler currently requires a native Darwin or Linux LLVM 23 library')
  endif
  if not fs.is_absolute(mandarin_air_llvm) or not fs.is_file(mandarin_air_llvm)
    error('air-llvm-library must name an existing absolute shared-library path')
  endif
  mandarin_air_llvm_dep = declare_dependency(
    include_directories : llvm_include,
    link_args : [mandarin_air_llvm],
  )
  mandarin_air = static_library(
    'mandarin_air_to_nir',
    ['air_to_nir.c', 'air_metadata.c', 'air_texture.c', 'air_call.c', 'air_math.c',
     'air_precise.c', 'air_simd.c',
     'air_matrix.c', 'air_constants.c', 'air_calls.c', 'air_commands.c', 'air_log.c',
     'air_stitch.c'],
    include_directories : [inc_include, inc_src, inc_gpu],
    dependencies : [idep_nir, idep_mesautil, mandarin_air_llvm_dep],
  )
  mandarin_metal_input = get_option('metal-input-library')
  if mandarin_metal_input != ''
    if host_machine.system() != 'darwin' or not fs.is_absolute(mandarin_metal_input) or not fs.is_file(mandarin_metal_input)
      error('Metal assembly requires a matching Darwin Rust input static library')
    endif
    mandarin_metal_assembly = static_library(
      'mandarin_metal_assembly',
      'library_assembly.c',
      dependencies : [mandarin_air_llvm_dep],
      c_args : mandarin_strict_args,
    )
    # Ordinary archive extraction pulls the shared metadata inspector alone;
    # this local owner does not depend on NIR or any vendor compiler backend.
    mandarin_library_assembly_test = executable(
      'mandarin_library_assembly_test',
      'tests/library_assembly.c',
      dependencies : [mandarin_air_llvm_dep, dependency('appleframeworks', modules : ['CoreFoundation'])],
      link_with : [mandarin_metal_assembly, mandarin_air, mandarin_apple_source],
      link_args : [mandarin_metal_input, '-lresolv', '-liconv'],
      c_args : mandarin_strict_args,
      build_rpath : fs.parent(mandarin_air_llvm),
    )
    test('mandarin_library_assembly', mandarin_library_assembly_test, suite : 'mandarin')
  endif
  idep_mandarin_air = declare_dependency(
    link_with : [mandarin_air],
    include_directories : include_directories('.'),
    dependencies : [idep_nir, idep_mesautil, mandarin_air_llvm_dep],
  )
  # The device's compiler service: the AIR frontend over the binding ABI.
  mandarin_metal_compiler = static_library(
    'mandarin_metal_compiler',
    'metal_compiler.c',
    include_directories : [inc_include, inc_src, inc_gpu],
    dependencies : [idep_mandarin_air],
    link_with : [mandarin_metal_abi],
  )
  mandarin_threadgroup_nir_test = executable(
    'mandarin_threadgroup_nir_test',
    'tests/threadgroup_nir.c',
    include_directories : [inc_include, inc_src, inc_gpu],
    dependencies : [idep_mandarin_air],
    link_with : mandarin_metal_threadgroup,
    c_args : ['-Wall', '-Wextra', '-Wno-missing-field-initializers',
              '-Wno-sign-compare', '-Wno-type-limits'],
    build_rpath : fs.parent(mandarin_air_llvm),
  )
  test('mandarin_threadgroup_nir', mandarin_threadgroup_nir_test, suite : 'mandarin')
  mandarin_air_test_dependencies = [idep_mandarin_air]
  mandarin_air_test_links = []
  mandarin_air_test_args = []
  if with_nvidia
    mandarin_air_test_dependencies += [idep_nak]
    mandarin_air_test_links += mandarin_nak
    mandarin_air_test_args += ['-DMANDARIN_AIR_TEST_NAK']
    mandarin_nvidia_air_nak_test = executable(
      'mandarin_nvidia_air_nak_test',
      '../nvidia/tests/air_nak.c',
      include_directories : [inc_include, inc_src, inc_gpu],
      dependencies : [idep_mandarin_air, idep_nak],
      link_with : mandarin_nak,
      build_rpath : fs.parent(mandarin_air_llvm),
    )
    test('mandarin_nvidia_air_nak', mandarin_nvidia_air_nak_test,
         suite : ['mandarin', 'mandarin-air-input'])
  endif
  mandarin_air_to_nir_test = executable(
    'mandarin_air_to_nir_test',
    'tests/air_to_nir.c',
    include_directories : [inc_include, inc_src, inc_gpu],
    dependencies : mandarin_air_test_dependencies,
    link_with : mandarin_air_test_links,
    c_args : mandarin_air_test_args,
    build_rpath : fs.parent(mandarin_air_llvm),
  )
  test('mandarin_air_to_nir', mandarin_air_to_nir_test, suite : 'mandarin')
  mandarin_air_ssbo_test = executable(
    'mandarin_air_ssbo_test',
    'tests/air_ssbo.c',
    include_directories : [inc_include, inc_src, inc_gpu],
    dependencies : [idep_mandarin_air],
    build_rpath : fs.parent(mandarin_air_llvm),
  )
  test('mandarin_air_ssbo', mandarin_air_ssbo_test, suite : 'mandarin')
  mandarin_air_stage_test = executable(
    'mandarin_air_stage_test',
    'tests/air_stage.c',
    include_directories : [inc_include, inc_src, inc_gpu],
    dependencies : [idep_mandarin_air],
    build_rpath : fs.parent(mandarin_air_llvm),
  )
  test('mandarin_air_stage', mandarin_air_stage_test, suite : 'mandarin')
  mandarin_air_texture_test = executable(
    'mandarin_air_texture_test',
    'tests/air_texture.c',
    include_directories : [inc_include, inc_src, inc_gpu],
    dependencies : [idep_mandarin_air],
    link_with : mandarin_metal_abi,
    build_rpath : fs.parent(mandarin_air_llvm),
  )
  test('mandarin_air_texture', mandarin_air_texture_test, suite : 'mandarin')
  mandarin_air_builtins_test = executable(
    'mandarin_air_builtins_test',
    'tests/air_builtins.c',
    include_directories : [inc_include, inc_src, inc_gpu],
    dependencies : [idep_mandarin_air],
    link_with : mandarin_metal_abi,
    build_rpath : fs.parent(mandarin_air_llvm),
  )
  test('mandarin_air_builtins', mandarin_air_builtins_test, suite : 'mandarin')
  mandarin_air_render_io_test = executable(
    'mandarin_air_render_io_test',
    'tests/air_render_io.c',
    include_directories : [inc_include, inc_src, inc_gpu],
    dependencies : [idep_mandarin_air],
    link_with : mandarin_metal_abi,
    build_rpath : fs.parent(mandarin_air_llvm),
  )
  test('mandarin_air_render_io', mandarin_air_render_io_test, suite : 'mandarin')
  mandarin_air_stage_in_test = executable(
    'mandarin_air_stage_in_test',
    'tests/air_stage_in.c',
    include_directories : [inc_include, inc_src, inc_gpu],
    dependencies : [idep_mandarin_air],
    build_rpath : fs.parent(mandarin_air_llvm),
  )
  test('mandarin_air_stage_in', mandarin_air_stage_in_test, suite : 'mandarin')
  mandarin_air_math_test = executable(
    'mandarin_air_math_test',
    'tests/air_math.c',
    include_directories : [inc_include, inc_src, inc_gpu],
    dependencies : mandarin_air_test_dependencies,
    link_with : [mandarin_metal_abi, mandarin_air_test_links],
    c_args : mandarin_air_test_args,
    build_rpath : fs.parent(mandarin_air_llvm),
  )
  test('mandarin_air_math', mandarin_air_math_test, suite : 'mandarin', timeout : 120)
  mandarin_air_precise_test = executable(
    'mandarin_air_precise_test',
    'tests/air_precise.c',
    include_directories : [inc_include, inc_src, inc_gpu],
    dependencies : [idep_mandarin_air],
    build_rpath : fs.parent(mandarin_air_llvm),
  )
  test('mandarin_air_precise', mandarin_air_precise_test, suite : 'mandarin')
  mandarin_air_sync_test = executable(
    'mandarin_air_sync_test',
    'tests/air_sync.c',
    include_directories : [inc_include, inc_src, inc_gpu],
    dependencies : mandarin_air_test_dependencies,
    link_with : [mandarin_metal_abi, mandarin_air_test_links],
    c_args : mandarin_air_test_args,
    build_rpath : fs.parent(mandarin_air_llvm),
  )
  test('mandarin_air_sync', mandarin_air_sync_test, suite : 'mandarin')
  mandarin_air_memory_test = executable(
    'mandarin_air_memory_test',
    'tests/air_memory.c',
    include_directories : [inc_include, inc_src, inc_gpu],
    dependencies : mandarin_air_test_dependencies,
    link_with : [mandarin_metal_abi, mandarin_air_test_links],
    c_args : mandarin_air_test_args,
    build_rpath : fs.parent(mandarin_air_llvm),
  )
  test('mandarin_air_memory', mandarin_air_memory_test, suite : 'mandarin')
  mandarin_air_argument_buffer_test = executable(
    'mandarin_air_argument_buffer_test',
    'tests/air_argument_buffer.c',
    include_directories : [inc_include, inc_src, inc_gpu],
    dependencies : mandarin_air_test_dependencies,
    link_with : [mandarin_metal_abi, mandarin_air_test_links],
    c_args : mandarin_air_test_args,
    build_rpath : fs.parent(mandarin_air_llvm),
  )
  test('mandarin_air_argument_buffer', mandarin_air_argument_buffer_test, suite : 'mandarin')
  mandarin_air_commands_test = executable(
    'mandarin_air_commands_test',
    'tests/air_commands.c',
    include_directories : [inc_include, inc_src, inc_gpu],
    dependencies : mandarin_air_test_dependencies,
    link_with : [mandarin_metal_abi, mandarin_air_test_links],
    c_args : mandarin_air_test_args,
    build_rpath : fs.parent(mandarin_air_llvm),
  )
  test('mandarin_air_commands', mandarin_air_commands_test, suite : 'mandarin')
  mandarin_air_mesh_test = executable(
    'mandarin_air_mesh_test',
    'tests/air_mesh.c',
    include_directories : [inc_include, inc_src, inc_gpu],
    dependencies : mandarin_air_test_dependencies,
    link_with : [mandarin_metal_abi, mandarin_air_test_links],
    c_args : mandarin_air_test_args,
    build_rpath : fs.parent(mandarin_air_llvm),
  )
  test('mandarin_air_mesh', mandarin_air_mesh_test, suite : 'mandarin')
  mandarin_metal_compiler_test = executable(
    'mandarin_metal_compiler_test',
    'tests/metal_compiler.c',
    include_directories : [inc_include, inc_src, inc_gpu],
    dependencies : mandarin_air_test_dependencies,
    link_with : [mandarin_metal_compiler, mandarin_metal_abi, mandarin_air_test_links],
    c_args : mandarin_air_test_args,
    build_rpath : fs.parent(mandarin_air_llvm),
  )
  test('mandarin_metal_compiler', mandarin_metal_compiler_test, suite : 'mandarin')
  if with_nvidia
    # The shader coverage sweep over AIR modules compiled from MSL; a tool,
    # since its inputs are Apple compiler output.
    mandarin_metal_corpus = executable(
      'mandarin_metal_corpus',
      'tests/metal_corpus.c',
      include_directories : [inc_include, inc_src, inc_gpu],
      dependencies : mandarin_air_test_dependencies,
      link_with : [mandarin_metal_compiler, mandarin_metal_abi, mandarin_air_test_links],
      build_rpath : fs.parent(mandarin_air_llvm),
    )
    mandarin_nvidia_air_render_test = executable(
      'mandarin_nvidia_air_render_test',
      '../nvidia/tests/air_render.c',
      include_directories : [inc_include, inc_src, inc_gpu],
      dependencies : [idep_mandarin_air, idep_nak],
      link_with : mandarin_nak,
      build_rpath : fs.parent(mandarin_air_llvm),
    )
  endif
  if with_amd
    if with_amd_llvm
      mandarin_amd_air_llvm_test = executable(
        'mandarin_amd_air_llvm_test',
        '../amd/tests/air_llvm.c',
        include_directories : [inc_include, inc_src, inc_gpu, inc_amd, inc_amd_common,
                               include_directories('.')],
        # Keep the full matching development headers. idep_mandarin_air exposes
        # the narrow C-only header set, unsuitable for this C++ LLVM backend.
        dependencies : [idep_nir, idep_mesautil, dep_llvm, idep_amd_generated_headers],
        link_with : [mandarin_air, libamd_common_llvm, libamd_common,
                     mandarin_amd_llvm_float],
        link_args : mandarin_dead_strip,
        build_rpath : fs.parent(mandarin_air_llvm),
      )
      test('mandarin_amd_air_llvm', mandarin_amd_air_llvm_test,
           suite : ['mandarin', 'mandarin-air-input'])
    endif
    mandarin_amd_air_aco_test = executable(
      'mandarin_amd_air_aco_test',
      '../amd/tests/air_aco.c',
      include_directories : [inc_include, inc_src, inc_gpu, inc_amd, inc_amd_common],
      dependencies : [idep_mandarin_air, idep_aco, idep_amd_generated_headers] +
                     (with_amd_llvm ? [dep_llvm] : []),
      link_with : [libamd_common] + mandarin_aco_links,
      link_args : mandarin_dead_strip,
      build_rpath : fs.parent(mandarin_air_llvm),
    )
    test('mandarin_amd_air_aco', mandarin_amd_air_aco_test, suite : ['mandarin', 'mandarin-air-input'])
    # Original legacy-VS, NGG and PS lowerings for the offline render probe.
    mandarin_amd_render_lowering = static_library(
      'mandarin_amd_render_lowering',
      files(mesa_src / 'amd/common/nir/ac_nir_cull.c', mesa_src / 'amd/common/nir/ac_nir_lower_legacy_vs.c',
            mesa_src / 'amd/common/nir/ac_nir_lower_ngg.c', mesa_src / 'amd/common/nir/ac_nir_lower_ps_early.c',
            mesa_src / 'amd/common/nir/ac_nir_lower_ps_late.c', mesa_src / 'amd/common/nir/ac_nir_lower_resinfo.c',
            mesa_src / 'amd/common/nir/ac_nir_prerast_utils.c'),
      include_directories : [inc_include, inc_src, inc_gpu, inc_amd, inc_amd_common],
      dependencies : [idep_nir_headers, idep_mesautil, idep_amd_generated_headers],
      c_args : [no_override_init_args],
      gnu_symbol_visibility : 'hidden',
    )
    # Needs unchanged Apple VS/FS inputs; `cargo xtask gpu compilers` runs it
    # when they are supplied.
    mandarin_amd_air_render_test = executable(
      'mandarin_amd_air_render_test',
      '../amd/tests/air_render.c',
      include_directories : [inc_include, inc_src, inc_gpu, inc_amd, inc_amd_common],
      dependencies : [idep_mandarin_air, idep_aco, idep_amd_generated_headers] +
                     (with_amd_llvm ? [dep_llvm] : []),
      link_with : [mandarin_amd_render_lowering, libamd_common] + mandarin_aco_links,
      link_args : mandarin_dead_strip,
      build_rpath : fs.parent(mandarin_air_llvm),
    )
  endif
  if with_intel
    mandarin_intel_air_render_test = executable(
      'mandarin_intel_air_render_test',
      ['../intel/tests/air_render.c',
       '../intel/tests/air_render_elk.c'],
      include_directories : [inc_include, inc_src, inc_gpu, inc_intel],
      dependencies : [idep_mandarin_air, idep_intel_compiler_brw,
                      idep_intel_compiler_elk, idep_intel_compiler_gen,
                      idep_intel_dev, idep_mesautil],
      link_with : [libisl],
      c_args : ['-UNDEBUG'],
      build_rpath : fs.parent(mandarin_air_llvm),
    )
    mandarin_intel_air_brw_test = executable(
      'mandarin_intel_air_brw_test',
      '../intel/tests/air_brw.c',
      include_directories : [inc_include, inc_src, inc_gpu, inc_intel],
      dependencies : [idep_mandarin_air, idep_intel_compiler_brw, idep_intel_dev],
      build_rpath : fs.parent(mandarin_air_llvm),
    )
    test('mandarin_intel_air_brw', mandarin_intel_air_brw_test, suite : ['mandarin', 'mandarin-air-input'])
    mandarin_intel_air_elk_test = executable(
      'mandarin_intel_air_elk_test',
      '../intel/tests/air_elk.c',
      include_directories : [inc_include, inc_src, inc_gpu, inc_intel],
      dependencies : [idep_mandarin_air, idep_intel_compiler_elk,
                      idep_intel_compiler_gen, idep_intel_dev],
      link_with : [libisl],
      build_rpath : fs.parent(mandarin_air_llvm),
    )
    test('mandarin_intel_air_elk', mandarin_intel_air_elk_test, suite : ['mandarin', 'mandarin-air-input'])
  endif
endif

if with_nvidia
  mandarin_nvidia_image = static_library(
    'mandarin_nvidia_image',
    ['../nvidia/hosted/image.c', '../nvidia/hosted/image_copy.c'],
    include_directories : [inc_include, inc_src, inc_gpu, nvidia_headers],
    dependencies : [idep_nil, idep_mesautil],
  )
  mandarin_nvidia_image_test = executable(
    'mandarin_nvidia_image_test',
    '../nvidia/tests/image.c',
    include_directories : [inc_include, inc_src, inc_gpu, nvidia_headers],
    dependencies : [idep_nil, idep_mesautil],
    link_with : [mandarin_nvidia_image],
  )
  test('mandarin_nvidia_image', mandarin_nvidia_image_test, suite : 'mandarin')
  mandarin_nvidia_image_copy_test = executable(
    'mandarin_nvidia_image_copy_test',
    '../nvidia/tests/image_copy.c',
    include_directories : [inc_include, inc_src, inc_gpu, nvidia_headers],
    dependencies : [idep_nil, idep_mesautil],
    link_with : [mandarin_nvidia_image],
  )
  test('mandarin_nvidia_image_copy', mandarin_nvidia_image_copy_test, suite : 'mandarin')
  mandarin_nvidia_sampler = static_library(
    'mandarin_nvidia_sampler',
    '../nvidia/hosted/sampler.c',
    include_directories : [inc_include, inc_src, inc_gpu, nvidia_headers],
    dependencies : [idep_nil, idep_mesautil, dep_m],
  )
  mandarin_nvidia_sampler_test = executable(
    'mandarin_nvidia_sampler_test',
    '../nvidia/tests/sampler.c',
    include_directories : [inc_include, inc_src, inc_gpu, nvidia_headers],
    dependencies : [idep_nil, idep_mesautil, dep_m],
    link_with : [mandarin_nvidia_sampler, mandarin_nvidia_image],
  )
  test('mandarin_nvidia_sampler', mandarin_nvidia_sampler_test, suite : 'mandarin')
  mandarin_nvidia_compute = static_library(
    'mandarin_nvidia_compute',
    ['../nvidia/hosted/compute.c', mandarin_nvidia_compute_headers],
    include_directories : [inc_include, inc_src, inc_gpu,
                           nvidia_headers],
    dependencies : [idep_nak, idep_nir_headers, idep_mesautil],
  )
  if mandarin_air_llvm != ''
    mandarin_nvidia_compute_test = executable(
      'mandarin_nvidia_compute_test',
      '../nvidia/tests/compute.c',
      include_directories : [inc_include, inc_src, inc_gpu,
                             nvidia_headers],
      dependencies : [idep_mandarin_air, idep_nak],
      link_with : [mandarin_nvidia_compute, mandarin_nak],
      build_rpath : fs.parent(mandarin_air_llvm),
    )
    test('mandarin_nvidia_compute', mandarin_nvidia_compute_test, suite : 'mandarin')
    # Explicit retained raw inputs and a fresh artifact directory are supplied
    # by xtask. A missing fixture must never select a synthetic replacement.
    mandarin_nvidia_air_threadgroup_test = executable(
      'mandarin_nvidia_air_threadgroup_test',
      '../nvidia/tests/air_threadgroup.c',
      include_directories : [inc_include, inc_src, inc_gpu,
                             nvidia_headers],
      dependencies : [idep_mandarin_air, idep_nak, idep_mesautil],
      link_with : [mandarin_nvidia_compute, mandarin_nak],
      build_rpath : fs.parent(mandarin_air_llvm),
    )
  endif
  if mandarin_air_llvm != '' and mandarin_metal_input != ''
    mandarin_nvidia_air = static_library(
      'mandarin_nvidia_air',
      '../nvidia/hosted/air_compile.c',
      include_directories : [inc_include, inc_src, inc_gpu, nvidia_headers],
      dependencies : [idep_mandarin_air, idep_nak, idep_nir_headers],
      link_with : [mandarin_metal_assembly, mandarin_metal_threadgroup, mandarin_nak],
    )
    mandarin_nvidia_air_compile_test = executable(
      'mandarin_nvidia_air_compile_test',
      '../nvidia/tests/air_compile.c',
      include_directories : [inc_include, inc_src, inc_gpu,
                             nvidia_headers],
      dependencies : [idep_mandarin_air, idep_nak, idep_nir_headers,
                      dependency('appleframeworks', modules : ['CoreFoundation'])],
      link_with : [mandarin_nvidia_air, mandarin_nvidia_compute, mandarin_apple_source, mandarin_nak],
      link_args : [mandarin_metal_input, '-lresolv', '-liconv'],
      build_rpath : fs.parent(mandarin_air_llvm),
    )
    test('mandarin_nvidia_air_compile', mandarin_nvidia_air_compile_test,
         suite : ['mandarin', 'mandarin-owned-air'])
    # The test includes render_compile.c itself so it can feed synthetic NIR to
    # the private upload-image path; the second variant denies its allocations.
    foreach variant : [['', []], ['_alloc', ['-DMANDARIN_NVIDIA_RENDER_ALLOC_TEST']]]
      mandarin_nvidia_air_render_owned_test = executable(
        'mandarin_nvidia_air_render_owned_test' + variant[0],
        '../nvidia/tests/air_render_owned.c',
        include_directories : [inc_include, inc_src, inc_gpu,
                               nvidia_headers],
        dependencies : [idep_mandarin_air, idep_nak, idep_nir_headers, idep_mesautil,
                        dependency('appleframeworks', modules : ['CoreFoundation'])],
        link_with : [mandarin_metal_assembly, mandarin_apple_source, mandarin_nak],
        link_args : [mandarin_metal_input, '-lresolv', '-liconv'],
        c_args : variant[1],
        build_rpath : fs.parent(mandarin_air_llvm),
      )
      test('mandarin_nvidia_air_render_owned' + variant[0], mandarin_nvidia_air_render_owned_test, suite : 'mandarin')
    endforeach
  endif
  mandarin_nak_test = executable(
    'mandarin_nak_test',
    'tests/nak.c',
    include_directories : [inc_include, inc_src, inc_gpu],
    dependencies : [idep_nak, idep_nir, idep_mesautil],
    link_with : mandarin_nak,
  )
  test('mandarin_nak', mandarin_nak_test, suite : 'mandarin')
endif

if with_intel
  mandarin_intel_surface = static_library(
    'mandarin_intel_surface',
    ['../intel/hosted/surface.c',
     '../intel/hosted/image.c'],
    include_directories : [inc_include, inc_src, inc_gpu, inc_intel],
    dependencies : [dep_m, idep_mesautil, idep_intel_dev, idep_genxml],
    link_with : [libisl],
  )
  mandarin_intel_surface_test = executable(
    'mandarin_intel_surface_test',
    '../intel/tests/surface.c',
    include_directories : [inc_include, inc_src, inc_gpu, inc_intel],
    dependencies : [dep_m, idep_mesautil, idep_intel_dev],
    link_with : [mandarin_intel_surface, libisl],
  )
  test('mandarin_intel_surface', mandarin_intel_surface_test, suite : 'mandarin')
  mandarin_intel_image_bits = custom_target(
    'mandarin_intel_image_bits',
    input : [intel_genxml / 'gen_bits_header.py',
             intel_genxml / 'gen70.xml', intel_genxml / 'gen75.xml',
             intel_genxml / 'gen80.xml', intel_genxml / 'gen90.xml',
             intel_genxml / 'gen110.xml', intel_genxml / 'gen120.xml',
             intel_genxml / 'gen125.xml', intel_genxml / 'xe2.xml',
             intel_genxml / 'xe3.xml', intel_genxml / 'xe3p.xml'],
    output : 'image_bits.h',
    command : [prog_python, '@INPUT0@', '--include-symbols',
      'RENDER_SURFACE_STATE::Surface Base Address,RENDER_SURFACE_STATE::Surface Pitch,RENDER_SURFACE_STATE::Surface QPitch,RENDER_SURFACE_STATE::Width,RENDER_SURFACE_STATE::Height,RENDER_SURFACE_STATE::Depth,RENDER_SURFACE_STATE::Surface Format,RENDER_SURFACE_STATE::Surface Type,RENDER_SURFACE_STATE::Minimum Array Element,RENDER_SURFACE_STATE::Render Target View Extent,RENDER_SURFACE_STATE::Surface Min LOD,RENDER_SURFACE_STATE::MIP Count / LOD,RENDER_SURFACE_STATE::Auxiliary Surface Mode,RENDER_SURFACE_STATE::Number of Multisamples,RENDER_SURFACE_STATE::Surface Array',
      '-o', '@OUTPUT@', '@INPUT1@', '@INPUT2@', '@INPUT3@', '@INPUT4@', '@INPUT5@',
      '@INPUT6@', '@INPUT7@', '@INPUT8@', '@INPUT9@', '@INPUT10@'],
    depend_files : gen_pack_header_deps,
  )
  mandarin_intel_image_test = executable(
    'mandarin_intel_image_test',
    ['../intel/tests/image.c', mandarin_intel_image_bits],
    include_directories : [inc_include, inc_src, inc_gpu, inc_intel],
    dependencies : [dep_m, idep_mesautil, idep_intel_dev],
    link_with : [mandarin_intel_surface, libisl],
  )
  test('mandarin_intel_image', mandarin_intel_image_test, suite : 'mandarin')
  mandarin_intel_image_copy = static_library(
    'mandarin_intel_image_copy',
    '../intel/hosted/image_copy.c',
    include_directories : [inc_include, inc_src, inc_gpu, inc_intel],
    dependencies : [dep_m, idep_mesautil, idep_intel_dev],
    link_with : [mandarin_intel_surface, libisl],
  )
  mandarin_intel_image_copy_test = executable(
    'mandarin_intel_image_copy_test',
    '../intel/tests/image_copy.c',
    include_directories : [inc_include, inc_src, inc_gpu, inc_intel],
    dependencies : [dep_m, idep_mesautil, idep_intel_dev],
    link_with : [mandarin_intel_image_copy, libisl],
  )
  test('mandarin_intel_image_copy', mandarin_intel_image_copy_test, suite : 'mandarin')

  mandarin_intel_sampler = static_library(
    'mandarin_intel_sampler',
    ['../intel/hosted/sampler.c',
     '../intel/hosted/sampler80.c', '../intel/hosted/sampler90.c',
     '../intel/hosted/sampler110.c', '../intel/hosted/sampler120.c',
     '../intel/hosted/sampler125.c', '../intel/hosted/sampler200.c',
     '../intel/hosted/sampler300.c', '../intel/hosted/sampler350.c'],
    include_directories : [inc_include, inc_src, inc_gpu, inc_intel, inc_gallium,
                           include_directories(intel_genxml)],
    dependencies : [dep_m, idep_mesautil, idep_intel_dev, idep_genxml],
    link_with : [mandarin_intel_surface, libisl],
  )
  mandarin_intel_sampler_bits = custom_target(
    'mandarin_intel_sampler_bits',
    input : [intel_genxml / 'gen_bits_header.py',
             intel_genxml / 'gen80.xml', intel_genxml / 'gen90.xml',
             intel_genxml / 'gen110.xml', intel_genxml / 'gen120.xml',
             intel_genxml / 'gen125.xml', intel_genxml / 'xe2.xml',
             intel_genxml / 'xe3.xml', intel_genxml / 'xe3p.xml'],
    output : 'sampler_bits.h',
    command : [prog_python, '@INPUT0@', '--include-symbols',
      'SAMPLER_STATE::Texture LOD Bias,SAMPLER_STATE::Min Mode Filter,SAMPLER_STATE::Mag Mode Filter,SAMPLER_STATE::Mip Mode Filter,SAMPLER_STATE::LOD PreClamp Mode,SAMPLER_STATE::Min LOD,SAMPLER_STATE::Max LOD,SAMPLER_STATE::TCX Address Control Mode,SAMPLER_STATE::TCY Address Control Mode,SAMPLER_STATE::TCZ Address Control Mode,SAMPLER_STATE::U Address Min Filter Rounding Enable,SAMPLER_STATE::U Address Mag Filter Rounding Enable,SAMPLER_STATE::V Address Min Filter Rounding Enable,SAMPLER_STATE::V Address Mag Filter Rounding Enable,SAMPLER_STATE::R Address Min Filter Rounding Enable,SAMPLER_STATE::R Address Mag Filter Rounding Enable,SAMPLER_STATE::Border Color Pointer,SAMPLER_STATE::Shadow Function,SAMPLER_STATE::Sampler Disable,SAMPLER_STATE::Non-normalized Coordinate Enable,SAMPLER_STATE::Cube Surface Control Mode,SAMPLER_STATE::Maximum Anisotropy,SAMPLER_STATE::Anisotropic Algorithm,SAMPLER_STATE::Reduction Type,SAMPLER_STATE::Reduction Type Enable', '-o', '@OUTPUT@', '@INPUT1@', '@INPUT2@', '@INPUT3@', '@INPUT4@',
      '@INPUT5@', '@INPUT6@', '@INPUT7@', '@INPUT8@'],
    depend_files : gen_pack_header_deps,
  )
  mandarin_intel_sampler_test = executable(
    'mandarin_intel_sampler_test',
    ['../intel/tests/sampler.c', mandarin_intel_sampler_bits],
    include_directories : [inc_include, inc_src, inc_gpu, inc_intel, inc_gallium],
    dependencies : [dep_m, idep_mesautil, idep_intel_dev],
    link_with : [mandarin_intel_sampler, libisl],
  )
  test('mandarin_intel_sampler', mandarin_intel_sampler_test, suite : 'mandarin')

  # The native packet encoders run Mesa's unchanged generator over the packets
  # they select. As in the firmware image, the C library headers its packing
  # helpers include come from Mandarin's freestanding set.
  mandarin_intel_encoder_includes = include_directories(
    '../compat/freestanding', '../intel', intel_genxml)
  mandarin_intel_compute_headers = []
  foreach generation : [['125', 'gen125'], ['200', 'xe2'], ['300', 'xe3'], ['350', 'xe3p']]
    mandarin_intel_compute_headers += custom_target(
      'mandarin_intel_compute_@0@_pack'.format(generation[0]),
      input : [intel_genxml / 'gen_pack_header.py',
               intel_genxml / '@0@.xml'.format(generation[1])],
      output : 'gen@0@_compute_pack.h'.format(generation[0]),
      command : [prog_python, '@INPUT@', '--include-symbols',
                 'COMPUTE_WALKER,COMPUTE_WALKER_BODY,INTERFACE_DESCRIPTOR_DATA,POSTSYNC_DATA,PREF_SLM_ALLOCATION_SIZE'],
      capture : true,
      depend_files : gen_pack_header_deps,
    )
  endforeach
  mandarin_intel_gpgpu_headers = []
  foreach generation : ['70', '75', '80', '90', '110', '120']
    mandarin_intel_gpgpu_headers += custom_target(
      'mandarin_intel_gpgpu_@0@_pack'.format(generation),
      input : [intel_genxml / 'gen_pack_header.py',
               intel_genxml / 'gen@0@.xml'.format(generation)],
      output : 'gen@0@_dispatch_pack.h'.format(generation),
      command : [prog_python, '@INPUT@', '--include-symbols',
                 'GPGPU_WALKER,MEDIA_STATE_FLUSH'],
      capture : true,
      depend_files : gen_pack_header_deps,
    )
  endforeach
  mandarin_intel_gpgpu_native = static_library(
    'mandarin_intel_gpgpu_native',
    ['../intel/dispatch.c',
     '../intel/dispatch/gen70.c',
     '../intel/dispatch/gen75.c',
     '../intel/dispatch/gen80.c',
     '../intel/dispatch/gen90.c',
     '../intel/dispatch/gen110.c',
     '../intel/dispatch/gen120.c', mandarin_intel_gpgpu_headers],
    include_directories : [inc_include, inc_src, inc_gpu, inc_intel,
                           mandarin_intel_encoder_includes],
  )
  mandarin_intel_compute_native = static_library(
    'mandarin_intel_compute_native',
    ['../intel/compute_dispatch.c',
     '../intel/dispatch/compute125.c',
     '../intel/dispatch/compute200.c',
     '../intel/dispatch/compute300.c',
     '../intel/dispatch/compute350.c', mandarin_intel_compute_headers],
    include_directories : [inc_include, inc_src, inc_gpu, inc_intel,
                           mandarin_intel_encoder_includes],
  )
  # Keep these original policy TUs intact; mandarin_dead_strip removes their
  # unused device-query entry points.
  mandarin_intel_compute_policy = static_library(
    'mandarin_intel_compute_policy',
    ['../intel/hosted/compute.c',
     mesa_src / 'intel/common/intel_common.c', mesa_src / 'intel/common/intel_compute_slm.c'],
    include_directories : [inc_include, inc_src, inc_gpu, inc_intel],
    dependencies : [idep_intel_compiler_brw, idep_intel_dev, idep_mesautil],
    link_with : [libisl],
    c_args : mandarin_sections,
  )
  mandarin_intel_compute_program_test = executable(
    'mandarin_intel_compute_program_test',
    '../intel/tests/compute_program.c',
    include_directories : [inc_include, inc_src, inc_gpu, inc_intel],
    dependencies : [idep_intel_compiler_brw, idep_intel_dev, idep_mesautil],
    link_with : [mandarin_intel_compute_policy, mandarin_intel_compute_native, libisl],
    link_args : mandarin_dead_strip,
  )
  test('mandarin_intel_compute_program', mandarin_intel_compute_program_test, suite : 'mandarin')
  # The hosted legacy producer reuses the same original SLM policy archive and
  # the single native walker archive. Full hosted packers come from idep_genxml;
  # no new algorithm, duplicated policy TU or private header generator exists.
  mandarin_intel_legacy_compute = static_library(
    'mandarin_intel_legacy_compute',
    ['../intel/hosted/legacy_compute.c',
     '../intel/hosted/legacy70.c',
     '../intel/hosted/legacy75.c',
     '../intel/hosted/legacy80.c',
     '../intel/hosted/legacy90.c',
     '../intel/hosted/legacy110.c',
     '../intel/hosted/legacy120.c'],
    include_directories : [inc_include, inc_src, inc_gpu, inc_intel,
                           include_directories(intel_genxml)],
    dependencies : [dep_m, idep_genxml, idep_intel_compiler_brw,
                    idep_intel_compiler_elk, idep_intel_dev, idep_mesautil],
    link_with : [mandarin_intel_compute_policy, mandarin_intel_gpgpu_native, libisl],
  )
  mandarin_intel_legacy_compute_program_test = executable(
    'mandarin_intel_legacy_compute_program_test',
    ['../intel/tests/legacy_compute_program.c',
     '../intel/tests/legacy_elk_validate.c'],
    include_directories : [inc_include, inc_src, inc_gpu, inc_intel],
    dependencies : [idep_intel_compiler_brw, idep_intel_compiler_elk,
                    idep_intel_compiler_gen, idep_intel_dev, idep_mesautil],
    link_with : [mandarin_intel_legacy_compute],
    link_args : mandarin_dead_strip,
  )
  test('mandarin_intel_legacy_compute_program', mandarin_intel_legacy_compute_program_test,
       suite : 'mandarin')
  if mandarin_air_llvm != '' and mandarin_metal_input != ''
    mandarin_intel_air = static_library(
      'mandarin_intel_air',
      ['../intel/hosted/air_compile.c',
       '../intel/hosted/air_validate_elk.c'],
      include_directories : [inc_include, inc_src, inc_gpu, inc_intel],
      dependencies : [idep_mandarin_air, idep_intel_compiler_brw,
                      idep_intel_compiler_elk, idep_intel_compiler_gen,
                      idep_intel_dev, idep_mesautil],
      link_with : [mandarin_metal_assembly, mandarin_metal_threadgroup],
    )
    mandarin_intel_air_compile_test = executable(
      'mandarin_intel_air_compile_test',
      '../intel/tests/air_compile.c',
      include_directories : [inc_include, inc_src, inc_gpu, inc_intel,
                             include_directories('../intel/hosted')],
      dependencies : [idep_mandarin_air, idep_intel_compiler_brw,
                      idep_intel_compiler_elk, idep_intel_compiler_gen,
                      idep_intel_dev, idep_mesautil,
                      dependency('appleframeworks', modules : ['CoreFoundation'])],
      link_with : [mandarin_intel_air, mandarin_intel_surface,
                   mandarin_intel_compute_policy, mandarin_intel_compute_native,
                   mandarin_intel_legacy_compute, mandarin_intel_gpgpu_native,
                   libisl, mandarin_apple_source],
      link_args : [mandarin_metal_input, '-lresolv', '-liconv'] + mandarin_dead_strip,
      build_rpath : fs.parent(mandarin_air_llvm),
    )
    test('mandarin_intel_air_compile', mandarin_intel_air_compile_test,
         suite : ['mandarin', 'mandarin-owned-air'])
    test('mandarin_intel_air_compile_gen7_shared', mandarin_intel_air_compile_test,
         args : ['--gen7-shared'], suite : 'mandarin')
    # Needs the unchanged Apple triangle and the Intel render probe's
    # artifacts; `cargo xtask gpu compilers` runs both variants with them.
    # The test includes air_graphics.c itself; the second variant denies its
    # allocations.
    foreach variant : [['', []], ['_alloc', ['-DMANDARIN_INTEL_GRAPHICS_ALLOCATION_TEST']]]
      mandarin_intel_air_graphics_test = executable(
        'mandarin_intel_air_graphics_test' + variant[0],
        '../intel/tests/air_graphics.c',
        include_directories : [inc_include, inc_src, inc_gpu, inc_intel],
        dependencies : [idep_mandarin_air, idep_intel_compiler_brw,
                        idep_intel_compiler_elk, idep_intel_compiler_gen,
                        idep_intel_dev, idep_mesautil,
                        dependency('appleframeworks', modules : ['CoreFoundation'])],
        link_with : [mandarin_intel_air, mandarin_intel_surface,
                     mandarin_intel_compute_policy, mandarin_intel_compute_native,
                     mandarin_intel_legacy_compute, mandarin_intel_gpgpu_native,
                     libisl, mandarin_apple_source],
        link_args : [mandarin_metal_input, '-lresolv', '-liconv'] + mandarin_dead_strip,
        c_args : variant[1],
        build_rpath : fs.parent(mandarin_air_llvm),
      )
      test('mandarin_intel_air_graphics_permutation' + variant[0], mandarin_intel_air_graphics_test,
           args : ['--permutation'], suite : 'mandarin')
    endforeach
  endif
  if mandarin_air_llvm != ''
    mandarin_intel_fp_controls_test = executable(
      'mandarin_intel_fp_controls_test',
      ['../intel/tests/fp_controls.c',
       '../intel/tests/fp_controls_elk.c',
       '../intel/tests/legacy_elk_validate.c'],
      include_directories : [inc_include, inc_src, inc_gpu, inc_intel],
      dependencies : [idep_mandarin_air, idep_intel_compiler_brw,
                      idep_intel_compiler_elk, idep_intel_compiler_gen,
                      idep_intel_dev, idep_mesautil],
      link_with : [mandarin_intel_compute_policy, mandarin_intel_compute_native,
                   mandarin_intel_legacy_compute, libisl],
      link_args : mandarin_dead_strip,
      build_rpath : fs.parent(mandarin_air_llvm),
    )
    test('mandarin_intel_fp_controls', mandarin_intel_fp_controls_test, suite : 'mandarin')
    mandarin_intel_threadgroup_bits = custom_target(
      'mandarin_intel_threadgroup_bits',
      input : [intel_genxml / 'gen_bits_header.py',
               intel_genxml / 'gen70.xml', intel_genxml / 'gen75.xml',
               intel_genxml / 'gen80.xml', intel_genxml / 'gen90.xml',
               intel_genxml / 'gen110.xml', intel_genxml / 'gen120.xml',
               intel_genxml / 'gen125.xml', intel_genxml / 'xe2.xml',
               intel_genxml / 'xe3.xml', intel_genxml / 'xe3p.xml'],
      output : 'threadgroup_bits.h',
      command : [prog_python, '@INPUT0@', '--include-symbols',
        'COMPUTE_WALKER::body,COMPUTE_WALKER_BODY::Interface Descriptor,INTERFACE_DESCRIPTOR_DATA::Shared Local Memory Size,INTERFACE_DESCRIPTOR_DATA::Number Of Barriers,INTERFACE_DESCRIPTOR_DATA::Number of Threads in GPGPU Thread Group,INTERFACE_DESCRIPTOR_DATA::Preferred SLM Allocation Size,INTERFACE_DESCRIPTOR_DATA::Barrier Enable',
        '-o', '@OUTPUT@', '@INPUT1@', '@INPUT2@', '@INPUT3@', '@INPUT4@', '@INPUT5@',
        '@INPUT6@', '@INPUT7@', '@INPUT8@', '@INPUT9@', '@INPUT10@'],
      depend_files : gen_pack_header_deps,
    )
    mandarin_intel_air_threadgroup_test = executable(
      'mandarin_intel_air_threadgroup_test',
      ['../intel/tests/air_threadgroup.c',
       '../intel/tests/air_threadgroup_elk.c',
       '../intel/tests/legacy_elk_validate.c', mandarin_intel_threadgroup_bits],
      include_directories : [inc_include, inc_src, inc_gpu, inc_intel],
      dependencies : [idep_mandarin_air, idep_intel_compiler_brw,
                      idep_intel_compiler_elk, idep_intel_compiler_gen,
                      idep_intel_dev, idep_mesautil],
      link_with : [mandarin_intel_compute_policy, mandarin_intel_compute_native,
                   mandarin_intel_legacy_compute, libisl],
      link_args : mandarin_dead_strip,
      build_rpath : fs.parent(mandarin_air_llvm),
    )
  endif
  mandarin_elk_test = executable(
    'mandarin_elk_test',
    'tests/elk.c',
    include_directories : [inc_include, inc_src, inc_gpu, inc_intel],
    dependencies : [idep_intel_compiler_elk, idep_intel_compiler_gen,
                    idep_intel_dev, idep_mesautil],
    link_with : [libisl],
  )
  test('mandarin_elk', mandarin_elk_test, suite : 'mandarin')
  mandarin_brw_test = executable(
    'mandarin_brw_test',
    'tests/brw.c',
    include_directories : [inc_include, inc_src, inc_gpu, inc_intel],
    dependencies : [idep_intel_compiler_brw, idep_intel_dev, idep_mesautil],
  )
  test('mandarin_brw', mandarin_brw_test, suite : 'mandarin')
endif

if with_amd
  mandarin_amd_sampler = static_library(
    'mandarin_amd_sampler',
    '../amd/hosted/sampler.c',
    include_directories : [inc_include, inc_src, inc_gpu, inc_amd, inc_amd_common, inc_gallium],
    dependencies : [idep_mesautil, idep_amd_generated_headers],
    link_with : [libamd_common],
  )
  mandarin_amd_sampler_test = executable(
    'mandarin_amd_sampler_test',
    '../amd/tests/sampler.c',
    include_directories : [inc_include, inc_src, inc_gpu, inc_amd, inc_amd_common, inc_gallium],
    dependencies : [idep_mesautil, idep_amd_generated_headers],
    link_with : [mandarin_amd_sampler, libamd_common],
    link_args : mandarin_dead_strip,
  )
  test('mandarin_amd_sampler', mandarin_amd_sampler_test, suite : 'mandarin')
  mandarin_amd_surface_test = executable(
    'mandarin_amd_surface_test',
    ['../amd/tests/surface.c', mesa_src / 'amd/common/amdgpu_devices.c'],
    include_directories : [inc_include, inc_src, inc_gpu, inc_amd, inc_amd_common],
    dependencies : [idep_mesautil, idep_amd_generated_headers],
    link_with : [libamd_common],
    link_args : mandarin_dead_strip,
    c_args : cpp_args_addrlib,
  )
  test('mandarin_amd_surface', mandarin_amd_surface_test, suite : 'mandarin')
  mandarin_amd_buffer = static_library(
    'mandarin_amd_buffer',
    '../amd/hosted/buffer.c',
    include_directories : [inc_include, inc_src, inc_gpu, inc_amd, inc_amd_common],
    dependencies : [idep_mesautil, idep_amd_generated_headers],
    link_with : [libamd_common],
  )
  mandarin_amd_buffer_test = executable(
    'mandarin_amd_buffer_test',
    '../amd/tests/buffer.c',
    include_directories : [inc_include, inc_src, inc_gpu, inc_amd, inc_amd_common],
    dependencies : [idep_mesautil, idep_amd_generated_headers],
    link_with : [mandarin_amd_buffer, libamd_common],
    link_args : mandarin_dead_strip,
  )
  test('mandarin_amd_buffer', mandarin_amd_buffer_test, suite : 'mandarin')
  mandarin_amd_image = static_library(
    'mandarin_amd_image',
    ['../amd/hosted/image.c', '../amd/hosted/image_resource.c',
     '../amd/hosted/image_copy.c'],
    include_directories : [inc_include, inc_src, inc_gpu, inc_amd, inc_amd_common, inc_gallium],
    dependencies : [idep_mesautil, idep_amd_generated_headers],
    link_with : [mandarin_amd_buffer, libamd_common],
    c_args : cpp_args_addrlib,
  )
  mandarin_amd_image_test = executable(
    'mandarin_amd_image_test',
    ['../amd/tests/image.c', mesa_src / 'amd/common/amdgpu_devices.c'],
    include_directories : [inc_include, inc_src, inc_gpu, inc_amd, inc_amd_common, inc_gallium],
    dependencies : [idep_mesautil, idep_amd_generated_headers],
    link_with : [mandarin_amd_image],
    link_args : mandarin_dead_strip,
    c_args : cpp_args_addrlib,
  )
  test('mandarin_amd_image', mandarin_amd_image_test, suite : 'mandarin')
  mandarin_amd_image_resource_test = executable(
    'mandarin_amd_image_resource_test',
    ['../amd/tests/image_resource.c', mesa_src / 'amd/common/amdgpu_devices.c'],
    include_directories : [inc_include, inc_src, inc_gpu, inc_amd, inc_amd_common, inc_gallium],
    dependencies : [idep_mesautil, idep_amd_generated_headers],
    link_with : [mandarin_amd_image],
    link_args : mandarin_dead_strip,
    c_args : cpp_args_addrlib,
  )
  test('mandarin_amd_image_resource', mandarin_amd_image_resource_test, suite : 'mandarin')
  mandarin_amd_image_copy_test = executable(
    'mandarin_amd_image_copy_test',
    ['../amd/tests/image_copy.c', mesa_src / 'amd/common/amdgpu_devices.c'],
    include_directories : [inc_include, inc_src, inc_gpu, inc_amd, inc_amd_common, inc_gallium],
    dependencies : [idep_mesautil, idep_amd_generated_headers],
    link_with : [mandarin_amd_image],
    link_args : mandarin_dead_strip,
    c_args : cpp_args_addrlib,
  )
  test('mandarin_amd_image_copy', mandarin_amd_image_copy_test, suite : 'mandarin')
  mandarin_amd_commands = static_library(
    'mandarin_amd_commands',
    '../amd/hosted/commands.c',
    include_directories : [inc_include, inc_src, inc_gpu, inc_amd, inc_amd_common],
    dependencies : [idep_mesautil, idep_amd_generated_headers],
    link_with : [libamd_common],
  )
  # Rust's command tests borrow immutable metadata, not a hardware device.
  # Keep the fixture separate while inheriting Mesa's detected host settings.
  mandarin_amd_commands_fixture = static_library(
    'mandarin-amd-commands-test',
    '../amd/tests/commands_fixture.c',
    include_directories : [inc_include, inc_src, inc_gpu, inc_amd, inc_amd_common],
    dependencies : [idep_mesautil, idep_amd_generated_headers],
  )

  mandarin_amd_compute = static_library(
    'mandarin_amd_compute',
    ['../amd/hosted/compute.c', '../amd/hosted/compute_policy.c',
     '../amd/hosted/llvm_compute.c'],
    include_directories : [inc_include, inc_src, inc_gpu, inc_amd, inc_amd_common],
    dependencies : [idep_nir_headers, idep_mesautil, idep_amd_generated_headers],
    link_with : [mandarin_amd_buffer, mandarin_amd_commands, libamd_common],
  )
  mandarin_amd_compute_test = executable(
    'mandarin_amd_compute_test',
    '../amd/tests/compute.c',
    include_directories : [inc_include, inc_src, inc_gpu, inc_amd, inc_amd_common],
    dependencies : [idep_aco, idep_nir, idep_mesautil, idep_amd_generated_headers] +
                   (with_amd_llvm ? [dep_llvm] : []),
    link_with : [mandarin_amd_compute] + mandarin_aco_links + (with_amd_llvm ? [mandarin_amd_llvm_float] : []),
    link_args : mandarin_dead_strip,
    c_args : ['-DMANDARIN_AMD_TEST_LLVM=' + (with_amd_llvm ? '1' : '0')],
  )
  test('mandarin_amd_compute', mandarin_amd_compute_test, suite : 'mandarin')
  if mandarin_air_llvm != '' and mandarin_metal_input != ''
    mandarin_amd_air = static_library(
      'mandarin_amd_air',
      '../amd/hosted/air_compile.c',
      include_directories : [inc_include, inc_src, inc_gpu, inc_amd, inc_amd_common],
      dependencies : [idep_mandarin_air, idep_aco, idep_amd_generated_headers] +
                     (with_amd_llvm ? [dep_llvm] : []),
      link_with : [mandarin_metal_assembly, mandarin_metal_threadgroup, mandarin_amd_buffer, libamd_common] + mandarin_aco_links,
    )
    mandarin_amd_air_compile_test = executable(
      'mandarin_amd_air_compile_test',
      '../amd/tests/air_compile.c',
      include_directories : [inc_include, inc_src, inc_gpu, inc_amd, inc_amd_common],
      dependencies : [idep_mandarin_air, idep_aco, idep_amd_generated_headers,
                      dependency('appleframeworks', modules : ['CoreFoundation'])] +
                     (with_amd_llvm ? [dep_llvm] : []),
      link_with : [mandarin_amd_air, mandarin_amd_compute, mandarin_apple_source] + mandarin_aco_links,
      link_args : [mandarin_metal_input, '-lresolv', '-liconv'] + mandarin_dead_strip,
      build_rpath : fs.parent(mandarin_air_llvm),
    )
    test('mandarin_amd_air_compile', mandarin_amd_air_compile_test,
         suite : ['mandarin', 'mandarin-owned-air'])
  endif
  if mandarin_air_llvm != '' and with_amd_llvm
    mandarin_amd_air_threadgroup_test = executable(
      'mandarin_amd_air_threadgroup_test',
      '../amd/tests/air_threadgroup.c',
      include_directories : [inc_include, inc_src, inc_gpu, inc_amd, inc_amd_common,
                             include_directories('.')],
      dependencies : [idep_nir, idep_aco, idep_mesautil, dep_llvm,
                      idep_amd_generated_headers],
      link_with : [mandarin_air, mandarin_amd_compute, mandarin_amd_llvm_float,
                   libamd_common_llvm, libamd_common],
      link_args : mandarin_dead_strip,
      c_args : ['-DMANDARIN_AMD_TEST_LLVM=1'],
      build_rpath : fs.parent(mandarin_air_llvm),
    )
  endif

  mandarin_amd_commands_test = executable(
    'mandarin_amd_commands_test',
    '../amd/tests/commands.c',
    include_directories : [inc_include, inc_src, inc_gpu, inc_amd, inc_amd_common],
    dependencies : [idep_mesautil, idep_amd_generated_headers],
    link_with : [mandarin_amd_commands, libamd_common],
    link_args : mandarin_dead_strip,
  )
  test('mandarin_amd_commands', mandarin_amd_commands_test, suite : 'mandarin')

  mandarin_aco_test = executable(
    'mandarin_aco_test',
    'tests/aco.c',
    include_directories : [inc_include, inc_src, inc_gpu, inc_amd, inc_amd_common],
    dependencies : [idep_aco, idep_nir, idep_mesautil, idep_amd_generated_headers] +
                   (with_amd_llvm ? [dep_llvm] : []),
    link_with : [libamd_common] + mandarin_aco_links,
    link_args : mandarin_dead_strip,
  )
  test('mandarin_aco', mandarin_aco_test, suite : 'mandarin')
endif
