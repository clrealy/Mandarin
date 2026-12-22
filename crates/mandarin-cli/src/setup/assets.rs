//! The `mandarin.efi` this `mandarin` installs: the boot image `cargo xtask dist`
//! embeds in it (see `build.rs`).
use anyhow::Result;
use std::path::PathBuf;

#[cfg(mandarin_boot_image)]
const IMAGE: &[u8] = include_bytes!(concat!(env!("OUT_DIR"), "/mandarin.efi"));

/// The embedded image, written where setup reads its inputs from.
#[cfg(mandarin_boot_image)]
pub(super) fn resolve() -> Result<PathBuf> {
    let directory = std::env::temp_dir().join("Mandarin");
    std::fs::create_dir_all(&directory)?;
    let path = directory.join("mandarin.efi");
    crate::efi::write_atomic(&path, IMAGE, false)?;
    Ok(path)
}

#[cfg(not(mandarin_boot_image))]
pub(super) fn resolve() -> Result<PathBuf> {
    anyhow::bail!(
        "this mandarin was built without its boot image: build it with `cargo xtask dist`, which \
         embeds it"
    )
}
