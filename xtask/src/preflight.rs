//! What `cargo xtask dist` and `check` need of this computer, checked before
//! either starts, so one message lists everything to install or set.
use crate::tools;
use anyhow::{Result, bail};

/// Every problem at once, or nothing.
pub fn run() -> Result<()> {
    report(&problems())
}

/// What `cargo xtask dist` needs: what [`run`] checks, and the tool the
/// Intel and AMD Vulkan drivers of a shipped image build with, which the
/// image's build would otherwise find missing only after hours of LLVM.
pub fn dist() -> Result<()> {
    let mut problems = problems();
    problems.extend(crate::gpu::shipped_drivers_problem());
    report(&problems)
}

/// What every build of Mandarin needs of this computer.
fn problems() -> Vec<String> {
    let mut problems = Vec::new();
    if let Err(error) = crate::clang::toolset() {
        problems.extend(error.to_string().lines().map(str::to_owned));
    }
    if tools::which("git").is_none() {
        problems.push("install git, which checks out the pinned sources".into());
    }
    if let Some(problem) = crate::gpu::toolchain::python_problem() {
        problems.push(problem);
    }
    if tools::toolchain_llvm_tool("llvm-objcopy").is_none()
        && tools::which("llvm-objcopy").is_none()
    {
        problems.push(
            "install the Rust llvm-tools component (rustup component add llvm-tools), whose \
             llvm-objcopy prepares the boot image"
                .into(),
        );
    }
    problems
}

fn report(problems: &[String]) -> Result<()> {
    if problems.is_empty() {
        return Ok(());
    }
    bail!(
        "this computer cannot build Mandarin yet:\n  - {}",
        problems.join("\n  - ")
    )
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn every_problem_is_listed_once() {
        assert!(report(&[]).is_ok());
        let text = report(&["install git".into(), "install libclang 21".into()])
            .unwrap_err()
            .to_string();
        assert_eq!(
            text,
            "this computer cannot build Mandarin yet:\n  - install git\n  - install libclang 21"
        );
    }
}
