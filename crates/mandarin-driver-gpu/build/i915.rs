//! i915: the `i915-y` composite of its own Makefile, display included,
//! compiled unchanged in Mandarin's Linux environment, for the Gen9 GPUs
//! (Skylake to Comet Lake) xe does not drive, and the kernel services it
//! imports that the environment does not yet supply.
//!
//! Every source compiles. Each is compiled on its own, so that when one stops
//! compiling every other failure is found by the same build: each is written
//! with its first errors to `i915/sizing.txt`, and the build fails. The image's
//! import check (`image::link`) holds [`OPEN`] to exactly the services the
//! objects reach that the environment lacks or defines only as a trap, which
//! is what remains of the port.
//!
//! No image carries it yet. xe's display code is i915's (`DRM_XE_DISPLAY`), so
//! an image cannot link both as they stand: build with `i915-port` and without
//! `xe-port`. No stack admits an Intel GPU to it either (`src/stack.rs`).
use super::kbuild::{Config, Kbuild};
use super::native::{self, Linux};
use mandarin_c_build::linux::Module;
use mandarin_c_build::linux_capture::{self as initcalls, Unit, UnitSpec};
use std::{
    env, fs,
    path::{Path, PathBuf},
    thread,
};

const I915: &str = "../../third_party/linux/drivers/gpu/drm/i915";
const AUTOCONF: &str = "../mandarin-linux/src/compat/generated/autoconf.h";
const MODULE: Module<'static> = Module {
    name: "i915",
    file: "drivers/gpu/drm/i915/i915",
};
const COMPOSITE: &str = "i915";

/// i915's Kconfig symbols, selected for its own build alone: Mandarin's header
/// leaves i915 out, as it links xe, whose display code is i915's and reads
/// none of them.
const KCONFIG: [(&str, &str); 2] = [
    ("CONFIG_DRM_I915", "1"),
    // Kconfig's default: no device needs force-probing (`i915_params.c`).
    ("CONFIG_DRM_I915_FORCE_PROBE", "\"\""),
];

/// The kernel services i915 imports that Mandarin's Linux environment lacks, or
/// defines only as a trap, by what i915 needs each for. Building fails when
/// the imports change, so each supplied service leaves this list with its
/// change.
const OPEN: super::image::Open = &[
    // Linux code runs on one processor; these reach the others.
    (
        "writing back and invalidating every processor's caches",
        &["wbinvd_on_all_cpus"],
    ),
    ("cross-processor calls", &["on_each_cpu_cond_mask"]),
    (
        "user address spaces, for userptr objects and CPU mappings",
        &[
            "apply_to_page_range",
            "compat_vma_mmap",
            "find_vma",
            "pin_user_pages_fast",
            "unpin_user_pages",
            "vm_mmap",
            "zap_special_vma_range",
        ],
    ),
    ("mapping device frames into the kernel", &["vmap_pfn"]),
    (
        "shmem writeback and the page cache, for the object shrinker",
        &[
            "folio_redirty_for_writepage",
            "kernel_write",
            "unlock_page",
            "writeback_iter",
        ],
    ),
    (
        "memory-pressure notifiers, for the object shrinker",
        &[
            "register_oom_notifier",
            "register_vmap_purge_notifier",
            "unregister_oom_notifier",
            "unregister_vmap_purge_notifier",
        ],
    ),
    (
        "the stolen memory range x86's early quirks reserve",
        &["intel_graphics_stolen_res"],
    ),
    (
        "I/O resource allocation, for stolen memory and BARs",
        &[
            "__devm_request_region",
            "pci_bus_alloc_resource",
            "pcibios_align_resource",
            "release_resource",
        ],
    ),
    (
        "PCI D3cold control, for runtime power management",
        &["pci_d3cold_disable", "pci_d3cold_enable"],
    ),
    (
        "the intel_ips platform driver, for frequency control",
        &["ips_link_to_i915_driver"],
    ),
    (
        "relay channels, for GuC log capture",
        &[
            "relay_buf_full",
            "relay_close",
            "relay_flush",
            "relay_open",
            "relay_switch_subbuf",
        ],
    ),
    (
        "seq_file, for debugfs and sysfs text",
        &[
            "seq_lseek",
            "seq_read",
            "single_open",
            "single_open_size",
            "single_release",
        ],
    ),
    (
        "sysfs binary attributes, for the error state",
        &["device_create_bin_file", "device_remove_bin_file"],
    ),
    (
        "the driver core's device lookups and links",
        &[
            "class_find_device",
            "device_find_child",
            "device_link_del",
            "platform_device_register_full",
        ],
    ),
    (
        "reopening a file without a VFS path",
        &["mandarin_linux_reopen_unowned_path"],
    ),
    (
        "rescheduling, lock and interrupt synchronization",
        &[
            "__cond_resched_lock",
            "_atomic_dec_and_lock_irqsave",
            "synchronize_hardirq",
        ],
    ),
    ("the raw monotonic clock", &["ktime_get_raw_fast_ns"]),
    (
        "string and user-input parsing",
        &["kstrtoint_from_user", "strim"],
    ),
];

/// The unit of i915's own `module_init` (`i915_module.c`).
const INITCALLS: UnitSpec = UnitSpec {
    scope: mandarin_c_build::linux_capture::Scope {
        slice: "gpu",
        group: "i915",
        group_ordinal: 35,
        unit_ordinal: 1,
        global_ordinal: 35,
    },
    source: "drivers/gpu/drm/i915/i915_module",
    module: MODULE.name,
    file: MODULE.file,
};
fn initcalls_unit() -> Unit {
    INITCALLS.into()
}

/// One source's outcome.
enum Outcome {
    Compiled(PathBuf),
    Failed {
        source: PathBuf,
        errors: Vec<String>,
    },
}

pub fn port(linux: &Linux) -> super::image::Driver {
    let mut header = fs::read_to_string(AUTOCONF).expect("read Mandarin's Kconfig header");
    for (symbol, value) in KCONFIG {
        header.push_str(&format!("\n#define {symbol} {value}"));
    }
    let config = Config::parse(&header).unwrap_or_else(|error| panic!("{AUTOCONF}: {error}"));
    let kbuild = Kbuild::read(Path::new(I915), &config).unwrap_or_else(|error| panic!("{error}"));
    for file in &kbuild.files {
        println!("cargo:rerun-if-changed={}", file.display());
    }
    let output = mandarin_c_build::linux_build::out_dir().join("i915");
    fs::create_dir_all(&output).expect("create i915's output directory");
    let sources = kbuild
        .objects(COMPOSITE)
        .unwrap_or_else(|error| panic!("{error}"))
        .iter()
        .map(|object| Path::new(I915).join(object).with_extension("c"))
        .filter(|source| *source != initcalls_unit().path())
        .collect::<Vec<_>>();
    let mut includes = vec![output.clone()];
    includes.extend(kbuild.includes.iter().cloned());
    includes.extend(
        kbuild
            .tree_includes
            .iter()
            .map(|directory| Path::new(native::LINUX).join(directory)),
    );
    let mut build = mandarin_c_build::native::configure();
    linux
        .environment
        .profile(&mut build, None, &includes, Some(&MODULE));
    mandarin_c_build::linux_build::upstream_warnings(&mut build);
    for flag in &kbuild.optional_flags {
        build.flag_if_supported(flag);
    }
    // `-DI915`, by which the display code it shares with xe knows its driver.
    for (name, value) in &kbuild.defines {
        build.define(name, value.as_deref());
    }
    for (symbol, value) in KCONFIG {
        build.define(symbol, value);
    }
    build.opt_level(2).cargo_metadata(false);
    let compiler = build.get_compiler();
    // The command each source compiles with, one argument a line, run from
    // this crate's directory: one source recompiles in seconds by hand, where
    // this build first rebuilds the whole environment.
    let command = compiler.to_command();
    let mut arguments = vec![command.get_program().to_string_lossy().into_owned()];
    arguments.extend(
        command
            .get_args()
            .map(|argument| argument.to_string_lossy().into_owned()),
    );
    fs::write(output.join("command.txt"), arguments.join("\n") + "\n")
        .expect("write i915's compile command");
    let jobs = env::var("NUM_JOBS")
        .ok()
        .and_then(|jobs| jobs.parse().ok())
        .unwrap_or(1)
        .max(1);
    let outcomes = thread::scope(|scope| {
        sources
            .chunks(sources.len().div_ceil(jobs).max(1))
            .map(|chunk| {
                let (compiler, output) = (&compiler, &output);
                scope.spawn(move || {
                    chunk
                        .iter()
                        .map(|source| compile(compiler, output, source))
                        .collect::<Vec<_>>()
                })
            })
            .collect::<Vec<_>>()
            .into_iter()
            .flat_map(|compiling| compiling.join().expect("a compiling thread"))
            .collect::<Vec<_>>()
    });
    let mut objects = Vec::new();
    let mut failures = Vec::new();
    for outcome in outcomes {
        match outcome {
            Outcome::Compiled(object) => objects.push(object),
            Outcome::Failed { source, errors } => failures.push((source, errors)),
        }
    }
    let report = output.join("sizing.txt");
    write_report(&report, &kbuild, sources.len(), objects.len(), &failures);
    assert!(
        failures.is_empty(),
        "{} of i915's {} sources do not compile: {}",
        failures.len(),
        sources.len(),
        report.display()
    );
    let initcall_compiler = initcalls::compiler(&build);
    let placement = initcalls::Placement::new(
        &initcalls_unit().path(),
        &mandarin_c_build::linux_build::out_dir(),
        &[
            Path::new("../.."),
            initcall_compiler.parent().expect("compiler root"),
        ],
    )
    .expect("i915 source placement");
    let captured = initcalls::compile(
        &build,
        Path::new("../mandarin-linux/src/compat/mandarin/registration.h"),
        INITCALLS,
        &placement,
    );
    build
        .objects(objects)
        .object(captured.object())
        .compile("mandarin-i915");
    super::image::Driver {
        name: MODULE.name,
        spec: INITCALLS,
        captured,
        archive: mandarin_c_build::linux_build::out_dir().join("libmandarin-i915.a"),
        open: OPEN,
    }
}

/// Compile one source on its own, keeping its object or its errors.
fn compile(compiler: &cc::Tool, output: &Path, source: &Path) -> Outcome {
    let relative = source.strip_prefix(I915).unwrap_or(source);
    let object = output.join("objects").join(relative).with_extension("o");
    fs::create_dir_all(object.parent().expect("an object's directory"))
        .expect("create an object's directory");
    let result = compiler
        .to_command()
        .arg("-c")
        .arg(source)
        .arg("-o")
        .arg(&object)
        .output();
    match result {
        Ok(done) if done.status.success() => Outcome::Compiled(object),
        Ok(done) => Outcome::Failed {
            source: relative.to_path_buf(),
            errors: String::from_utf8_lossy(&done.stderr)
                .lines()
                .filter(|line| line.contains("error:"))
                .take(3)
                .map(str::to_owned)
                .collect(),
        },
        Err(error) => Outcome::Failed {
            source: relative.to_path_buf(),
            errors: vec![format!("the compiler did not run: {error}")],
        },
    }
}

/// Write what the build found: the composite's size, the Makefile's rules a
/// port would carry out, and each source that did not compile with its
/// first errors.
fn write_report(
    path: &Path,
    kbuild: &Kbuild,
    sources: usize,
    compiled: usize,
    failures: &[(PathBuf, Vec<String>)],
) {
    let mut text = format!(
        "i915 sizing build\n\nsources in the i915-y composite (less i915_module.c): {sources}\n\
         compiled: {compiled}\nnot compiled: {}\n\n",
        failures.len()
    );
    text.push_str("Makefile rules a port must carry out or refuse:\n");
    for rule in &kbuild.rules {
        text.push_str(&format!("  {} : {}\n", rule.targets, rule.prerequisites));
    }
    text.push_str("\nsources that did not compile, with their first errors:\n");
    let mut failures = failures.to_vec();
    failures.sort();
    for (source, errors) in &failures {
        text.push_str(&format!("\n{}\n", source.display()));
        for error in errors {
            text.push_str(&format!("    {error}\n"));
        }
    }
    fs::write(path, text).expect("write i915's sizing report");
}
