<h1 align="center">
  <img src="assets/mandarin-icon.png" alt="" width="96"><br>
  Mandarin
</h1>

<p align="center">A fork of <a href="https://github.com/tylertms/Stela">Stela</a>.</p>

A translation-based Apple Silicon layer for x86-64 PCs. It is a UEFI boot
program with an arm64-to-x86-64 translator, a Metal driver for NVIDIA, AMD and
Intel GPUs and a model of Apple silicon hardware. Mandarin currently presents
itself as an M2 Mac mini.

> [!WARNING]
Mandarin is still in development. It is slow and still may not boot on supported hardware. Fixes are on the way, please submit a GitHub Issue with your boot logs if you encounter an error!

## Translator

An ahead-of-time and just-in-time compiler translates arm64e code to x86-64.
It covers more than 3,000 AArch64 instruction encodings, maps guest registers
to host registers and caches translated code.

## Metal driver

The Metal driver compiles AIR, Metal's shader IR, directly to NIR, Mesa's IR,
and supports the Metal3 and Apple7 GPU families. One device serves whichever
GPU the PC has: nouveau with NVK and NAK for NVIDIA, amdgpu with RADV and ACO
for AMD, xe with ANV and BRW for Intel. Graphics built into the processor
serve the Metal device when they are the only GPU; beside a discrete GPU that
draws, they show its frames on the displays wired to them.

> [!NOTE]
NVIDIA is the stack with the most hardware behind it. The AMD and Intel
stacks are newer: only the GPUs listed below have pinned firmware, and far
fewer boards have been checked on real hardware.

## Hardware requirements

| Part | Requirement |
|---|---|
| CPU | Intel or AMD x86-64-v2 (Intel Nehalem, AMD Bulldozer or newer). AVX2 and AVX-512 are used when present. |
| Memory | 8 GB or more. |
| Firmware | 64-bit UEFI with Secure Boot off. |
| GPU | NVIDIA GeForce GTX 16 or RTX 20, 30, 40 or 50 series.<br>AMD Radeon RX 9070, 9070 XT (Navi 48), RX 6800, 6800 XT, 6900 XT, 6950 XT (Navi 21), and Ryzen 7000 or 9000 desktop graphics (Raphael, Granite Ridge).<br>Intel Tiger Lake, Rocket Lake, Alder Lake S, P or N, Raptor Lake S, P or U, Meteor Lake, Arrow Lake, Lunar Lake, Panther Lake, Wildcat Lake, and Arc A-series (DG2), B-series (Battlemage) or DG1. Ice Lake and older need i915, which Mandarin does not have. |
| Disk | NVMe, or SATA in AHCI mode. 60 GB or more for macOS: a GPT partition or a whole disk to erase. |
| USB stick | 8 GB for the Online installer, 32 GB for the Offline installer. |
| Ethernet | Intel I225, I226, I210, I211, I350, 82574L, 82575, 82576, 82579, 82580, I217, I218, I219.<br>Realtek RTL8111, RTL8168, RTL8169, RTL8411, RTL8125, RTL8126, Killer E2600, E3000.<br>Broadcom BCM5720, BCM5761, BCM5762.<br>Aquantia AQC100, AQC107, AQC108, AQC109, AQC111, AQC112, AQC113, AQC114, AQC115C, AQC116C.<br>Qualcomm Atheros AR8131, AR8132, AR8151, AR8152, AR8161, AR8162, AR8171, AR8172, Killer E2200, E2400, E2500.<br>USB: Realtek RTL8152, RTL8153, RTL8156, ASIX AX88179, AX88178A, AX88772, CDC ECM and NCM. |
| Wi-Fi | None currently supported. |
| Bluetooth | None currently supported. |
| Audio | None currently supported. |
| USB | xHCI (USB 3) and EHCI controllers, hubs, USB disks. |
| Input | USB keyboards and mice. PS/2 keyboards, mice and Synaptics or Elantech touchpads. |

## Install

1. Download `mandarin` from the
   [releases page](https://github.com/clrealy/Mandarin/releases).
2. Run `sudo ./mandarin` (Linux, macOS) or double-click `mandarin.exe`
   (Windows).
3. Choose the USB stick and the installer, then confirm. This erases the USB
   stick.
4. Boot the PC from the USB stick.

Prefer a window? Put `mandarin-gui` (`mandarin-gui.exe` on Windows) in the
same folder as `mandarin` and open it: Mandarin USB Writer lists the USB
sticks, takes the same choices and runs `mandarin create` for you, showing
its output. On Linux and macOS it asks for your computer password, since
writing a disk needs `sudo`; on Windows it offers to restart as
administrator.

## Update

Download the new `mandarin`, plug the USB stick in and run:

```sh
sudo ./mandarin update
```

On Windows, open Terminal with Run as administrator and run:

```
.\mandarin.exe update
```

## Logs

If Mandarin does not work, plug the USB stick into any computer with `mandarin` and
save the boot log. Include `log.txt` in your GitHub Issue. Save it before you
start Mandarin again many times: the log keeps the start of each of the last
eight boots, but only the latest part of a long run.

```sh
sudo ./mandarin log --output log.txt
```

On Windows, open Terminal with Run as administrator and run:

```
.\mandarin.exe log --output log.txt
```

## Build

You need [Rust](https://rustup.rs), git, Python 3.10 or newer, and LLVM 21,
22 or 23 with Clang, LLD and libclang. On macOS, Xcode's Apple clang 21 or
newer also works.

`mandarin` carries the NVIDIA, AMD and Intel GPU drivers, and the AMD and Intel
Vulkan drivers build with more: glslangValidator 12.2 or newer, LLVM's
static libraries and libclang-cpp of the same LLVM, and SPIRV-Tools and
SPIRV-LLVM-Translator, which `.github/spirv.sh` builds. `cargo xtask dist`
checks for glslangValidator before it starts. On Ubuntu 24.04, with LLVM 21
from [apt.llvm.org](https://apt.llvm.org):

```sh
sudo apt install clang-21 lld-21 llvm-21-dev libclang-21-dev \
  libclang-cpp21-dev glslang-tools cmake ninja-build
```

Then:

```sh
git clone https://github.com/clrealy/Mandarin
cd Mandarin
export PATH="/usr/lib/llvm-21/bin:$PATH"
bash .github/spirv.sh .tools/spirv
export PKG_CONFIG_PATH="$PWD/.tools/spirv/lib/pkgconfig"
cargo xtask dist
```

This writes `target/release/mandarin` and `target/release/mandarin-gui`. The
first build fetches and compiles Linux, Mesa and LLVM sources and takes a
long time.

## Legal

Mandarin contains no Apple software. You are responsible for following Apple's
software license agreement and terms of use.

Mandarin's code is GPL-2.0-or-later. See [LICENSE](LICENSE) and [NOTICE](NOTICE).

## Community

[Discord Server](https://discord.gg/aSkwrJEMYc)
