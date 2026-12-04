//! What the window asks `mandarin` to do: the disks it lists and the one
//! `create` command line a write runs. Pure, so the tests read it without a
//! window or a disk.
use serde::Deserialize;
use std::path::PathBuf;

/// One disk `mandarin disks --json` lists.
#[derive(Deserialize, Debug, Clone, PartialEq, Eq)]
pub struct Disk {
    /// As `create` takes it: `/dev/sdb`, `disk5`, `PhysicalDrive2`.
    pub disk: String,
    pub name: String,
    pub bytes: u64,
    /// Its size as `mandarin` shows it, which `--confirm-disk` accepts.
    pub size: String,
    pub contents: String,
    pub mandarin: bool,
    pub typed_reason: Option<String>,
}

impl Disk {
    /// The line the list shows.
    pub fn label(&self) -> String {
        let mut text = format!("{}  {}  {}", self.disk, self.name, self.size);
        if self.mandarin {
            text.push_str("  (Mandarin stick)");
        }
        text
    }

    /// `typed` names this disk as `mandarin` checks `--confirm-disk`: its
    /// model or its size, ignoring case and spaces, and for a whole number
    /// of GB also without the `.0`. `mandarin` checks again; this only
    /// keeps the button off until it would pass.
    pub fn confirmed_by(&self, typed: &str) -> bool {
        let squeeze = |text: &str| {
            text.split_whitespace()
                .collect::<String>()
                .to_ascii_lowercase()
        };
        let typed = squeeze(typed);
        if typed.is_empty() {
            return false;
        }
        let size = squeeze(&self.size);
        typed == squeeze(&self.name)
            || typed == size
            || size
                .strip_suffix(".0gb")
                .is_some_and(|whole| typed == format!("{whole}gb"))
    }
}

/// Read `mandarin disks --json`.
pub fn disks(json: &str) -> Result<Vec<Disk>, String> {
    serde_json::from_str(json).map_err(|error| format!("mandarin listed no disks: {error}"))
}

/// The installer `create` makes.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum Installer {
    /// Offline when it fits, as `mandarin` decides.
    Automatic,
    /// macOS copied to the stick: 32 GB or more, no internet at install.
    Offline,
    /// macOS downloaded during the install.
    Online,
}

/// What the window holds when the write starts.
#[derive(Clone, Debug, Default, PartialEq, Eq)]
pub struct Choices {
    pub disk: String,
    pub confirm: String,
    pub installer: Option<Installer>,
    /// A version (27.2), build (26B123), or `latest`; empty for latest.
    pub macos: String,
    /// An IPSW to use instead of downloading; empty to download.
    pub ipsw: String,
    /// The Wi-Fi network the install joins; empty for none.
    pub wifi: String,
}

/// `mandarin create`'s arguments for `choices`, with the Wi-Fi passphrase
/// read from `passphrase_file` when a network is named.
pub fn create_arguments(choices: &Choices, passphrase_file: Option<&PathBuf>) -> Vec<String> {
    let mut words = vec![
        "create".to_owned(),
        choices.disk.clone(),
        "--confirm-disk".to_owned(),
        choices.confirm.trim().to_owned(),
    ];
    match choices.installer {
        Some(Installer::Offline) => words.extend(["--installer".into(), "offline".into()]),
        Some(Installer::Online) => words.extend(["--installer".into(), "online".into()]),
        Some(Installer::Automatic) | None => {}
    }
    let macos = choices.macos.trim();
    if !macos.is_empty() {
        words.extend(["--macos".into(), macos.to_owned()]);
    }
    let ipsw = choices.ipsw.trim();
    if !ipsw.is_empty() {
        words.extend(["--ipsw".into(), ipsw.to_owned()]);
    }
    let wifi = choices.wifi.trim();
    if wifi.is_empty() {
        words.extend(["--wifi".into(), "none".into()]);
    } else {
        words.extend(["--wifi".into(), wifi.to_owned()]);
        if let Some(file) = passphrase_file {
            words.extend(["--wifi-passphrase-file".into(), file.display().to_string()]);
        }
    }
    // No terminal answers: accept the downloads `create` would ask about.
    // Erasing is confirmed by --confirm-disk alone.
    words.push("--yes".into());
    words
}

/// A line of `mandarin`'s output without its terminal colors and with a
/// progress bar's carriage returns kept to the last redraw.
pub fn clean_line(line: &str) -> String {
    let line = line
        .rsplit('\r')
        .find(|part| !part.is_empty())
        .unwrap_or("");
    let mut out = String::with_capacity(line.len());
    let mut chars = line.chars().peekable();
    while let Some(c) = chars.next() {
        if c == '\x1b' {
            if chars.peek() == Some(&'[') {
                chars.next();
                // Parameters and intermediates, then one final byte.
                for c in chars.by_ref() {
                    if ('@'..='~').contains(&c) {
                        break;
                    }
                }
            }
            continue;
        }
        out.push(c);
    }
    out
}

#[cfg(test)]
mod tests {
    use super::*;

    fn stick() -> Disk {
        Disk {
            disk: "/dev/sdb".into(),
            name: "Flash Drive".into(),
            bytes: 64_000_000_000,
            size: "64.0 GB".into(),
            contents: String::new(),
            mandarin: false,
            typed_reason: None,
        }
    }

    #[test]
    fn reads_what_mandarin_disks_prints() {
        let json = r#"[{"disk":"/dev/sdb","name":"Flash Drive","bytes":64000000000,
            "size":"64.0 GB","contents":"","mandarin":false,"typed_reason":null}]"#;
        assert_eq!(disks(json).unwrap(), [stick()]);
        assert!(disks("not json").is_err());
    }

    #[test]
    fn confirms_by_model_or_size_as_mandarin_does() {
        let disk = stick();
        for typed in [
            "Flash Drive",
            "flashdrive",
            "64.0 GB",
            "64.0GB",
            "64 GB",
            "64gb",
        ] {
            assert!(disk.confirmed_by(typed), "{typed}");
        }
        for typed in ["", "  ", "64", "65 GB", "Flash"] {
            assert!(!disk.confirmed_by(typed), "{typed}");
        }
    }

    #[test]
    fn the_command_names_the_disk_its_confirmation_and_no_wifi_by_default() {
        let choices = Choices {
            disk: "/dev/sdb".into(),
            confirm: " 64GB ".into(),
            ..Choices::default()
        };
        assert_eq!(
            create_arguments(&choices, None),
            [
                "create",
                "/dev/sdb",
                "--confirm-disk",
                "64GB",
                "--wifi",
                "none",
                "--yes"
            ]
        );
    }

    #[test]
    fn the_command_carries_every_choice() {
        let choices = Choices {
            disk: "PhysicalDrive2".into(),
            confirm: "Flash Drive".into(),
            installer: Some(Installer::Online),
            macos: "27.2".into(),
            ipsw: "C:\\images\\mac.ipsw".into(),
            wifi: "Home".into(),
        };
        let file = PathBuf::from("pass.txt");
        assert_eq!(
            create_arguments(&choices, Some(&file)),
            [
                "create",
                "PhysicalDrive2",
                "--confirm-disk",
                "Flash Drive",
                "--installer",
                "online",
                "--macos",
                "27.2",
                "--ipsw",
                "C:\\images\\mac.ipsw",
                "--wifi",
                "Home",
                "--wifi-passphrase-file",
                "pass.txt",
                "--yes",
            ]
        );
    }

    #[test]
    fn output_lines_lose_colors_and_redrawn_progress() {
        assert_eq!(clean_line("\x1b[1;31merror:\x1b[0m bad"), "error: bad");
        assert_eq!(clean_line("10%\r50%\r90%"), "90%");
        assert_eq!(clean_line("done\r"), "done");
    }
}
