//! The `mandarin` binary's entry point: runs `mandarin_cli::main` and returns its
//! exit code.
fn main() -> std::process::ExitCode {
    mandarin_cli::main()
}
