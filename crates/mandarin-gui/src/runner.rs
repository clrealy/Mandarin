//! Running `mandarin`: finding it, listing the disks, and a `create` whose
//! output the window shows line by line. Writing a disk needs administrator
//! rights: on Linux and macOS the window runs `mandarin` through `sudo` with
//! the password it was given, unless it runs as root; on Windows the window
//! itself runs as administrator ([`restart_as_administrator`]).
use std::io::{BufRead, BufReader, Read, Write};
use std::path::PathBuf;
use std::process::{Child, Command, Stdio};
use std::sync::mpsc::{Receiver, Sender, channel};
use std::thread;

/// The `mandarin` command: `MANDARIN_CLI`, else the one beside this
/// program, else the one on `PATH`.
pub fn mandarin() -> PathBuf {
    if let Some(path) = std::env::var_os("MANDARIN_CLI") {
        return path.into();
    }
    let name = if cfg!(windows) {
        "mandarin.exe"
    } else {
        "mandarin"
    };
    std::env::current_exe()
        .ok()
        .and_then(|exe| exe.parent().map(|dir| dir.join(name)))
        .filter(|path| path.is_file())
        .unwrap_or_else(|| name.into())
}

fn command(program: &PathBuf) -> Command {
    let mut command = Command::new(program);
    // Plain text for the log: no colors, no animated bars.
    command
        .env("NO_COLOR", "1")
        .env("CLICOLOR", "0")
        .env("TERM", "dumb");
    #[cfg(windows)]
    {
        use std::os::windows::process::CommandExt;
        const CREATE_NO_WINDOW: u32 = 0x0800_0000;
        command.creation_flags(CREATE_NO_WINDOW);
    }
    command
}

/// `mandarin disks --json`'s output, or why it failed.
pub fn list_disks() -> Result<String, String> {
    let program = mandarin();
    let output = command(&program)
        .args(["disks", "--json"])
        .stdin(Stdio::null())
        .output()
        .map_err(|error| format!("could not run {}: {error}", program.display()))?;
    if !output.status.success() {
        return Err(format!(
            "{} disks failed: {}",
            program.display(),
            String::from_utf8_lossy(&output.stderr).trim()
        ));
    }
    Ok(String::from_utf8_lossy(&output.stdout).into_owned())
}

/// This program can write disks without asking: root on Unix, an elevated
/// administrator on Windows.
pub fn administrator() -> bool {
    #[cfg(unix)]
    {
        // SAFETY: geteuid has no preconditions.
        unsafe { libc::geteuid() == 0 }
    }
    #[cfg(windows)]
    {
        // SAFETY: IsUserAnAdmin takes no arguments.
        unsafe { windows_sys::Win32::UI::Shell::IsUserAnAdmin() != 0 }
    }
    #[cfg(not(any(unix, windows)))]
    {
        false
    }
}

/// Start this program again as administrator, through the UAC dialog.
/// The caller exits once it returns `Ok`.
#[cfg(windows)]
pub fn restart_as_administrator() -> Result<(), String> {
    use std::os::windows::ffi::OsStrExt;
    use windows_sys::Win32::UI::{Shell::ShellExecuteW, WindowsAndMessaging::SW_SHOWNORMAL};
    let exe = std::env::current_exe().map_err(|error| error.to_string())?;
    let wide = |text: &std::ffi::OsStr| text.encode_wide().chain([0]).collect::<Vec<u16>>();
    let (verb, file) = (wide("runas".as_ref()), wide(exe.as_os_str()));
    // SAFETY: both strings are NUL-terminated and outlive the call.
    let result = unsafe {
        ShellExecuteW(
            std::ptr::null_mut(),
            verb.as_ptr(),
            file.as_ptr(),
            std::ptr::null(),
            std::ptr::null(),
            SW_SHOWNORMAL,
        )
    };
    // ShellExecuteW reports success as a value above 32.
    if result as usize > 32 {
        Ok(())
    } else {
        Err("Windows did not start Mandarin USB Writer as administrator".into())
    }
}

/// A `create` in progress.
pub struct Job {
    /// Each line `mandarin` prints, on stdout or stderr.
    pub lines: Receiver<String>,
    child: Child,
    /// The Wi-Fi passphrase file, removed when the write ends.
    passphrase_file: Option<PathBuf>,
}

impl Job {
    /// Stop the write. `mandarin` resumes a stopped create with `repair`.
    pub fn cancel(&mut self) {
        let _ = self.child.kill();
    }
}

impl Drop for Job {
    fn drop(&mut self) {
        if let Some(file) = &self.passphrase_file {
            let _ = std::fs::remove_file(file);
        }
    }
}

/// A file only this user can read holding `passphrase`, for
/// `--wifi-passphrase-file`.
pub fn passphrase_file(passphrase: &str) -> Result<PathBuf, String> {
    let path = std::env::temp_dir().join(format!("mandarin-wifi-{}.txt", std::process::id()));
    let mut options = std::fs::OpenOptions::new();
    options.write(true).create(true).truncate(true);
    #[cfg(unix)]
    {
        use std::os::unix::fs::OpenOptionsExt;
        options.mode(0o600);
    }
    let mut file = options
        .open(&path)
        .map_err(|error| format!("could not write the Wi-Fi passphrase file: {error}"))?;
    file.write_all(passphrase.as_bytes())
        .map_err(|error| format!("could not write the Wi-Fi passphrase file: {error}"))?;
    Ok(path)
}

/// Start `mandarin` with `arguments`: directly as administrator, otherwise
/// on Unix through `sudo` with `password`.
pub fn start(
    arguments: Vec<String>,
    password: &str,
    passphrase_file: Option<PathBuf>,
) -> Result<Job, String> {
    let elevate = cfg!(unix) && !administrator();
    spawn(&mandarin(), elevate, arguments, password, passphrase_file)
}

fn spawn(
    program: &PathBuf,
    elevate: bool,
    arguments: Vec<String>,
    password: &str,
    passphrase_file: Option<PathBuf>,
) -> Result<Job, String> {
    let mut child = if elevate {
        let mut sudo = command(&"sudo".into());
        // -S reads the password from stdin, -k asks for it every time so a
        // wrong one fails here, -p "" prints no prompt into the log.
        sudo.args(["-S", "-k", "-p", "", "--"])
            .arg(program)
            .args(&arguments);
        sudo
    } else {
        let mut direct = command(program);
        direct.args(&arguments);
        direct
    }
    .stdin(Stdio::piped())
    .stdout(Stdio::piped())
    .stderr(Stdio::piped())
    .spawn()
    .map_err(|error| format!("could not run {}: {error}", program.display()))?;
    if let Some(mut stdin) = child.stdin.take()
        && elevate
    {
        let _ = writeln!(stdin, "{password}");
        // Closing stdin leaves `mandarin` without a terminal to ask at.
    }
    let (sender, lines) = channel();
    // The readers end when the pipes close; the window reads the exit
    // status with `finished`.
    forward(child.stdout.take().expect("piped"), sender.clone());
    forward(child.stderr.take().expect("piped"), sender);
    Ok(Job {
        lines,
        child,
        passphrase_file,
    })
}

/// Send each line `stream` prints, split at newlines and at progress
/// redraws.
fn forward(stream: impl Read + Send + 'static, sender: Sender<String>) {
    thread::spawn(move || {
        let mut reader = BufReader::new(stream);
        let mut buffer = Vec::new();
        loop {
            buffer.clear();
            match reader.read_until(b'\n', &mut buffer) {
                Ok(0) | Err(_) => break,
                Ok(_) => {
                    let text = String::from_utf8_lossy(&buffer);
                    let line = crate::plan::clean_line(text.trim_end_matches(['\n', '\r']));
                    if !line.trim().is_empty() && sender.send(line).is_err() {
                        break;
                    }
                }
            }
        }
    });
}

impl Job {
    /// The write's result once `mandarin` exited.
    pub fn finished(&mut self) -> Option<Result<(), String>> {
        match self.child.try_wait() {
            Ok(Some(status)) if status.success() => Some(Ok(())),
            Ok(Some(status)) => Some(Err(match status.code() {
                Some(code) => format!("mandarin stopped with exit code {code}"),
                None => "mandarin was stopped".into(),
            })),
            Ok(None) => None,
            Err(error) => Some(Err(error.to_string())),
        }
    }
}

#[cfg(all(test, unix))]
mod tests {
    use super::*;
    use std::time::{Duration, Instant};

    /// Run `script` as `mandarin` would run and collect what the window
    /// would show.
    fn run(script: &str, passphrase_file: Option<PathBuf>) -> (Vec<String>, Result<(), String>) {
        let words = vec!["-c".to_owned(), script.to_owned()];
        let mut job = spawn(&"sh".into(), false, words, "", passphrase_file).unwrap();
        let start = Instant::now();
        let result = loop {
            if let Some(result) = job.finished() {
                break result;
            }
            assert!(start.elapsed() < Duration::from_secs(10), "it never ended");
            thread::sleep(Duration::from_millis(20));
        };
        let mut lines = Vec::new();
        while let Ok(line) = job.lines.recv_timeout(Duration::from_millis(500)) {
            lines.push(line);
        }
        (lines, result)
    }

    #[test]
    fn shows_both_streams_without_colors_and_the_exit_code() {
        let (mut lines, result) = run(
            "echo one; printf '10%%\\r90%%\\n' >&2; printf '\\033[31merror:\\033[0m bad\\n' >&2; \
             [ -t 0 ] && echo terminal; exit 3",
            None,
        );
        lines.sort();
        assert_eq!(lines, ["90%", "error: bad", "one"]);
        assert_eq!(result, Err("mandarin stopped with exit code 3".into()));
    }

    #[test]
    fn a_finished_write_removes_the_passphrase_file() {
        let file = passphrase_file("secret pass").unwrap();
        let mode = std::os::unix::fs::PermissionsExt::mode(
            &std::fs::metadata(&file).unwrap().permissions(),
        );
        assert_eq!(mode & 0o777, 0o600);
        assert_eq!(std::fs::read_to_string(&file).unwrap(), "secret pass");
        let (_, result) = run("exit 0", Some(file.clone()));
        assert_eq!(result, Ok(()));
        // The job was dropped by `run`.
        assert!(!file.exists());
    }
}
