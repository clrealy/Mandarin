//! `mandarin disks`: the disks `create` may erase, as JSON for a front end
//! such as `mandarin-gui`. It reads what `create` reads to choose a stick
//! and changes nothing, so it needs no administrator rights.
use super::host::{self, Disk, Host};
use anyhow::Result;
use serde::Serialize;

/// One disk `create` may erase.
#[derive(Serialize, Debug, PartialEq, Eq)]
pub(crate) struct Entry {
    /// The disk as `create` takes it: `/dev/sdb`, `disk5`, `PhysicalDrive2`.
    pub(crate) disk: String,
    /// Its model.
    pub(crate) name: String,
    pub(crate) bytes: u64,
    /// Its size as `mandarin` shows it, which `--confirm-disk` accepts.
    pub(crate) size: String,
    /// Its partitions and where they are mounted; empty when it has none.
    pub(crate) contents: String,
    /// It holds a Mandarin setup.
    pub(crate) mandarin: bool,
    /// Why erasing it needs its model or size typed back; `None` for a USB
    /// stick.
    pub(crate) typed_reason: Option<&'static str>,
}

impl Entry {
    fn of(disk: &Disk) -> Self {
        Self {
            disk: format!("{}{}", host::DISK_PREFIX, disk.identifier),
            name: disk.name.clone(),
            bytes: disk.bytes,
            size: host::size_text(disk.bytes),
            contents: disk.contents(),
            mandarin: super::setup_volume(disk).is_some(),
            typed_reason: disk.why_typed(),
        }
    }
}

/// Every disk `create` may erase that has a medium in it, as `home` lists
/// sticks: removable, not the one this computer runs from, and not an empty
/// card reader.
pub(crate) fn entries(host: &dyn Host) -> Result<Vec<Entry>> {
    Ok(listed(&host.disks()?))
}

fn listed(disks: &[Disk]) -> Vec<Entry> {
    disks
        .iter()
        .filter(|disk| disk.erasable() && disk.bytes != 0)
        .map(Entry::of)
        .collect()
}

/// `mandarin disks`: the list as JSON, or one line per disk.
pub(crate) fn run(json: bool) -> Result<()> {
    let entries = entries(&host::System)?;
    if json {
        println!("{}", serde_json::to_string_pretty(&entries)?);
    } else if entries.is_empty() {
        println!("No stick is plugged in.");
    } else {
        for entry in &entries {
            println!("{} ({}, {})", entry.disk, entry.name, entry.size);
        }
    }
    Ok(())
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::setup::host::{Partition, Removal};

    fn disk(identifier: &str, removal: Removal, system: bool, bytes: u64) -> Disk {
        Disk {
            identifier: identifier.into(),
            name: "Flash Drive".into(),
            bytes,
            removal,
            system,
            partitions: vec![Partition {
                identifier: format!("{identifier}1"),
                content: "Microsoft Basic Data".into(),
                mount: None,
            }],
        }
    }

    #[test]
    fn lists_only_disks_create_may_erase() {
        let disks = [
            disk("a", Removal::Usb, false, 64_000_000_000),
            disk("b", Removal::Fixed, false, 64_000_000_000),
            disk("c", Removal::Usb, true, 64_000_000_000),
            disk("d", Removal::Usb, false, 0),
            disk("e", Removal::Drive, false, 1_000_000_000_000),
        ];
        let entries = listed(&disks);
        let names: Vec<_> = entries.iter().map(|e| e.disk.as_str()).collect();
        assert_eq!(
            names,
            [
                format!("{}a", host::DISK_PREFIX),
                format!("{}e", host::DISK_PREFIX)
            ]
        );
        assert_eq!(entries[0].size, "64.0 GB");
        assert_eq!(entries[0].contents, "1 partition");
        assert_eq!(entries[0].typed_reason, None);
        assert_eq!(entries[1].typed_reason, Some("is a USB drive, not a stick"));
    }

    #[test]
    fn json_names_every_field_the_gui_reads() {
        let entry = Entry::of(&disk("a", Removal::Usb, false, 64_000_000_000));
        let value = serde_json::to_value(&entry).unwrap();
        for field in [
            "disk",
            "name",
            "bytes",
            "size",
            "contents",
            "mandarin",
            "typed_reason",
        ] {
            assert!(value.get(field).is_some(), "{field} missing");
        }
    }
}
