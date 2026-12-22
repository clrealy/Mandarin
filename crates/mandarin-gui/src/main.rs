//! Mandarin USB Writer: one window that makes the USB stick that installs
//! macOS on a PC with Mandarin. It lists the sticks `mandarin disks` finds,
//! takes the choices `mandarin create` takes, and runs that command,
//! showing its output. Everything it writes, `mandarin` writes; the window
//! only asks.
#![cfg_attr(windows, windows_subsystem = "windows")]

mod plan;
mod runner;

use eframe::egui;
use plan::{Choices, Disk, Installer};

fn main() -> eframe::Result {
    let options = eframe::NativeOptions {
        viewport: egui::ViewportBuilder::default()
            .with_title("Mandarin USB Writer")
            .with_inner_size([640.0, 720.0])
            .with_min_inner_size([480.0, 520.0]),
        ..Default::default()
    };
    eframe::run_native(
        "Mandarin USB Writer",
        options,
        Box::new(|_| Ok(Box::new(Window::new()))),
    )
}

/// Where the window is.
enum Stage {
    Choosing,
    Writing(runner::Job),
    Done(Result<(), String>),
}

struct Window {
    disks: Result<Vec<Disk>, String>,
    selected: Option<usize>,
    choices: Choices,
    wifi_passphrase: String,
    /// The account password `sudo` asks for, on Linux and macOS without root.
    password: String,
    /// The person read the warning and agreed to erase the stick.
    agreed: bool,
    log: Vec<String>,
    stage: Stage,
}

impl Window {
    fn new() -> Self {
        let mut window = Self {
            disks: Ok(Vec::new()),
            selected: None,
            choices: Choices {
                installer: Some(Installer::Automatic),
                ..Choices::default()
            },
            wifi_passphrase: String::new(),
            password: String::new(),
            agreed: false,
            log: Vec::new(),
            stage: Stage::Choosing,
        };
        window.refresh();
        window
    }

    fn refresh(&mut self) {
        let previous = self.selected_disk().map(|disk| disk.disk.clone());
        self.disks = runner::list_disks().and_then(|json| plan::disks(&json));
        self.selected = self.disks.as_ref().ok().and_then(|disks| {
            disks
                .iter()
                .position(|disk| Some(&disk.disk) == previous.as_ref())
                .or((disks.len() == 1).then_some(0))
        });
    }

    fn selected_disk(&self) -> Option<&Disk> {
        let disks = self.disks.as_ref().ok()?;
        disks.get(self.selected?)
    }

    /// Why the write button is off, or `None` when it may start.
    fn blocked(&self) -> Option<&'static str> {
        let disk = self.selected_disk()?;
        #[cfg(windows)]
        if !runner::administrator() {
            return Some("Restart as administrator first");
        }
        if !disk.confirmed_by(&self.choices.confirm) {
            return Some("Type the stick's model or size to confirm");
        }
        if !self.agreed {
            return Some("Tick the box to agree to erasing the stick");
        }
        if !self.choices.wifi.trim().is_empty() && self.wifi_passphrase.is_empty() {
            return Some("Enter the Wi-Fi password, or leave the network empty");
        }
        if needs_password() && self.password.is_empty() {
            return Some("Enter your computer password: writing a disk needs it");
        }
        None
    }

    fn start(&mut self) {
        let Some(disk) = self.selected_disk().cloned() else {
            return;
        };
        self.choices.disk = disk.disk;
        self.log.clear();
        let passphrase_file = if self.choices.wifi.trim().is_empty() {
            None
        } else {
            match runner::passphrase_file(&self.wifi_passphrase) {
                Ok(file) => Some(file),
                Err(error) => {
                    self.stage = Stage::Done(Err(error));
                    return;
                }
            }
        };
        let arguments = plan::create_arguments(&self.choices, passphrase_file.as_ref());
        self.log.push(format!("$ mandarin {}", shown(&arguments)));
        self.stage = match runner::start(arguments, &self.password, passphrase_file) {
            Ok(job) => Stage::Writing(job),
            Err(error) => Stage::Done(Err(error)),
        };
        self.password.clear();
    }

    /// Take what the running write printed, and its end.
    fn poll(&mut self) {
        let Stage::Writing(job) = &mut self.stage else {
            return;
        };
        while let Ok(line) = job.lines.try_recv() {
            self.log.push(line);
        }
        if let Some(result) = job.finished() {
            // The last lines may still be in the pipe.
            while let Ok(line) = job
                .lines
                .recv_timeout(std::time::Duration::from_millis(200))
            {
                self.log.push(line);
            }
            self.stage = Stage::Done(result);
            self.agreed = false;
            self.choices.confirm.clear();
        }
    }

    fn choosing(&mut self, ui: &mut egui::Ui) {
        let writing = matches!(self.stage, Stage::Writing(_));
        ui.add_enabled_ui(!writing, |ui| {
            ui.horizontal(|ui| {
                ui.heading("1. Pick the stick");
                if ui.button("Refresh").clicked() {
                    self.refresh();
                }
            });
            match &self.disks {
                Err(error) => {
                    ui.colored_label(ui.visuals().error_fg_color, error);
                }
                Ok(disks) if disks.is_empty() => {
                    ui.label("No stick is plugged in. Plug one in and press Refresh.");
                }
                Ok(disks) => {
                    for (index, disk) in disks.iter().enumerate() {
                        ui.radio_value(&mut self.selected, Some(index), disk.label());
                    }
                }
            }
            if let Some(disk) = self.selected_disk().cloned() {
                if !disk.contents.is_empty() {
                    ui.label(format!("It holds {}.", disk.contents));
                }
                if let Some(reason) = &disk.typed_reason {
                    ui.colored_label(
                        ui.visuals().warn_fg_color,
                        format!("Careful: this disk {reason}."),
                    );
                }
            }

            ui.add_space(8.0);
            ui.heading("2. Choose the installer");
            ui.horizontal(|ui| {
                ui.radio_value(
                    &mut self.choices.installer,
                    Some(Installer::Automatic),
                    "Automatic",
                )
                .on_hover_text("Offline when the stick is big enough");
                ui.radio_value(
                    &mut self.choices.installer,
                    Some(Installer::Offline),
                    "Offline",
                )
                .on_hover_text("macOS on the stick (32 GB or more): no internet at install");
                ui.radio_value(
                    &mut self.choices.installer,
                    Some(Installer::Online),
                    "Online",
                )
                .on_hover_text("macOS downloads during the install");
            });
            egui::Grid::new("choices").num_columns(2).show(ui, |ui| {
                ui.label("macOS");
                ui.add(
                    egui::TextEdit::singleline(&mut self.choices.macos)
                        .hint_text("latest (or 27.2, or a build such as 26B123)"),
                );
                ui.end_row();
                ui.label("IPSW file");
                ui.add(
                    egui::TextEdit::singleline(&mut self.choices.ipsw)
                        .hint_text("optional: a downloaded .ipsw instead of downloading"),
                );
                ui.end_row();
                ui.label("Wi-Fi");
                ui.add(
                    egui::TextEdit::singleline(&mut self.choices.wifi)
                        .hint_text("optional: the network the install joins"),
                );
                ui.end_row();
                if !self.choices.wifi.trim().is_empty() {
                    ui.label("Wi-Fi password");
                    ui.add(egui::TextEdit::singleline(&mut self.wifi_passphrase).password(true));
                    ui.end_row();
                }
            });
            if !self.choices.wifi.trim().is_empty() {
                ui.small("The Wi-Fi password is stored in plain text on the stick.");
            }

            ui.add_space(8.0);
            ui.heading("3. Confirm and write");
            if let Some(disk) = self.selected_disk().cloned() {
                ui.colored_label(
                    ui.visuals().warn_fg_color,
                    format!("Everything on {} ({}) is erased.", disk.disk, disk.name),
                );
                egui::Grid::new("confirm").num_columns(2).show(ui, |ui| {
                    ui.label("Type its model or size");
                    ui.add(
                        egui::TextEdit::singleline(&mut self.choices.confirm)
                            .hint_text(format!("{} or {}", disk.name, disk.size)),
                    );
                    ui.end_row();
                    if needs_password() {
                        ui.label("Computer password");
                        ui.add(egui::TextEdit::singleline(&mut self.password).password(true))
                            .on_hover_text("Writing a disk needs administrator rights (sudo)");
                        ui.end_row();
                    }
                });
                ui.checkbox(&mut self.agreed, "Erase this stick and make the installer");
            } else {
                ui.label("Pick a stick first.");
            }
            #[cfg(windows)]
            if !runner::administrator() {
                ui.horizontal(|ui| {
                    ui.colored_label(
                        ui.visuals().warn_fg_color,
                        "Writing a stick needs administrator rights.",
                    );
                    if ui.button("Restart as administrator").clicked() {
                        match runner::restart_as_administrator() {
                            Ok(()) => std::process::exit(0),
                            Err(error) => self.stage = Stage::Done(Err(error)),
                        }
                    }
                });
            }
        });
        ui.add_space(4.0);
        ui.horizontal(|ui| match &mut self.stage {
            Stage::Writing(job) => {
                ui.spinner();
                ui.label("Writing the stick. Keep it plugged in.");
                if ui.button("Stop").clicked() {
                    job.cancel();
                }
            }
            _ => {
                let blocked = self.blocked();
                let button = ui.add_enabled(
                    self.selected_disk().is_some() && blocked.is_none(),
                    egui::Button::new("Write the stick"),
                );
                if let Some(reason) = blocked {
                    ui.weak(reason);
                }
                if button.clicked() {
                    self.start();
                }
            }
        });
    }
}

/// The command line as the log shows it.
fn shown(arguments: &[String]) -> String {
    arguments
        .iter()
        .map(|word| match word.contains(' ') {
            true => format!("\"{word}\""),
            false => word.clone(),
        })
        .collect::<Vec<_>>()
        .join(" ")
}

/// Writing needs a password: Linux or macOS without root, through `sudo`.
fn needs_password() -> bool {
    cfg!(unix) && !runner::administrator()
}

impl eframe::App for Window {
    fn ui(&mut self, ui: &mut egui::Ui, _frame: &mut eframe::Frame) {
        self.poll();
        let ctx = ui.ctx().clone();
        if matches!(self.stage, Stage::Writing(_)) {
            ctx.request_repaint_after(std::time::Duration::from_millis(100));
        }
        egui::Panel::bottom("log")
            .resizable(true)
            .default_size(220.0)
            .show(ui, |ui| {
                ui.horizontal(|ui| {
                    ui.strong("Output");
                    match &self.stage {
                        Stage::Done(Ok(())) => {
                            ui.colored_label(
                                egui::Color32::from_rgb(0x2e, 0xa0, 0x43),
                                "✔ The stick is ready. Boot the PC from it.",
                            );
                        }
                        Stage::Done(Err(error)) => {
                            ui.colored_label(ui.visuals().error_fg_color, format!("✖ {error}"));
                        }
                        _ => {}
                    }
                });
                egui::ScrollArea::vertical()
                    .stick_to_bottom(true)
                    .auto_shrink([false, false])
                    .show(ui, |ui| {
                        for line in &self.log {
                            ui.monospace(line);
                        }
                    });
            });
        egui::CentralPanel::default().show(ui, |ui| {
            egui::ScrollArea::vertical().show(ui, |ui| self.choosing(ui));
        });
    }
}
