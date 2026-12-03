//! `cargo xtask dist`: the release `mandarin` with its matching `mandarin.efi`
//! embedded. The boot image builds first, from the pinned sources `gpu
//! fetch` checks out; `mandarin-cli`'s build script then embeds the file
//! `MANDARIN_EFI` names. The embedded image carries no debug sections: setup
//! writes it beside the old one on the USB's 200 MiB EFI partition.
//!
//! Both halves are the ones that ship: the image carries every vendor's
//! GPU stack (`boot::Gpu::SHIPPED`) and `mandarin` the matching firmware
//! ports (`boot::SHIPPED_CLI_FEATURES`), so the sticks it makes hold the
//! files those drivers ask for.
use crate::tools::{cargo, exec, root};
use anyhow::Result;

pub fn run() -> Result<()> {
    crate::boot::vram_cap(
        std::env::var_os(crate::boot::VRAM_CAP_VARIABLE).is_some(),
        true,
    )?;
    crate::preflight::dist()?;
    crate::gpu::fetch::fetch(false)?;
    let built = crate::boot::build(true)?;
    let efi = built.with_file_name("mandarin-dist.efi");
    crate::boot::deploy_image(&built, &efi)?;
    let mut command = cargo();
    command
        .args(["build", "--release", "--locked", "-p", "mandarin-cli"])
        .args(["--features", &crate::boot::SHIPPED_CLI_FEATURES.join(",")])
        .env("MANDARIN_EFI", &efi);
    crate::clang::toolset()?.apply(&mut command);
    exec(&mut command)?;
    let release = root().join("target/release");
    println!("{}", release.join("mandarin").display());
    println!("{}", efi.display());
    Ok(())
}
