# Repository File Map — IdeaLinux

> 🌐 **Language:** **English** | [Español](../es/FILE_MAP.md) · 📖 [README](./README.md) · 🏛️ [Architecture](./ARCHITECTURE.md)

This document describes every tracked directory and file in the **IdeaLinux** Fedora (`x86_64`) compatibility project (`Release 6`), including inputs, outputs, and critical dependencies.

---

## Repository Root (`/`)

| Path | Exact Purpose | Inputs / Outputs | Critical Dependencies |
| :--- | :--- | :--- | :--- |
| [README.md](../../README.md) | Primary GitHub entry README (English) with cover screenshots & `> [!WARNING]` notice | Links to `docs/es/README.md`, `docs/en/*`, `LICENSE` | GitHub Flavored Markdown |
| [LICENSE](../../LICENSE) | Standard MIT License (`Copyright (c) 2026 IdeaLinux Contributors`) | Covers all original IdeaLinux source, scripts, and docs | None |
| [.gitignore](../../.gitignore) | Strict Git exclusion policy | Blocks `dist/`, `rpms/`, `*.log`, `*.deb`, `*.rpm`, compiled `.so`/`.o`/`.pyc` while tracking `assets/*.png` | Git |
| [assets/Image1.png](../../assets/Image1.png) | Cover screenshot of Fedora GNOME app launchers (`IdeaShare`, `IdeaShare Key`) | Displayed in `README.md` & `docs/*/README.md` | PNG (`1914x920`) |
| [assets/Image2.png](../../assets/Image2.png) | Cover screenshot of IdeaShare client running natively on Fedora GNOME Wayland | Displayed in `README.md` & `docs/*/README.md` | PNG (`1914x1047`) |
| `docs/en/` · `docs/es/` | Bilingual technical documentation (`README.md`, `ARCHITECTURE.md`, `FILE_MAP.md`) | Synchronized English and Spanish docs | Markdown |

---

## Local Build, Install & Packaging Scripts (Root)

| File | Exact Purpose | Inputs / Outputs / Responsibilities | Critical Dependencies |
| :--- | :--- | :--- | :--- |
| [build-fedora-port.sh](../../build-fedora-port.sh) | Master builder assembling local `dist/` staging tree | Reads user-supplied `com.huawei.ideashare_7.06.1.83_amd64.deb` (`$1`) & `uos_x86_64.deb` (`$2`); preserves `files/config/` untouched; isolates `key/` with `key/config/`; sets `key/config/log_config.xml` `<cacheSize>` to `1048576`/`524288`; compiles shims & `IdeaShareKey`; patches ELFs, `.rodata`, and `CaptureThreadFunc` (30 FPS @ `0x1a271c` / `0xbf21d`) | `ar`, `tar`, `gcc`, `python3`, `patch_elf_fedora.py` |
| [build-rpm.sh](../../build-rpm.sh) | Native Fedora RPM builder | Runs `build-fedora-port.sh` and invokes `rpmbuild` on `packaging/com.huawei.ideashare.spec`, writing to git-ignored `rpms/x86_64/` | `rpmbuild` |
| [install-fedora.sh](../../install-fedora.sh) | Direct Fedora system installer (`root`) | Checks native libs in `/usr/lib64`, installs `dist/` to `/opt/apps` & `/usr`, sets `setcap -r` on `IdeaShare` and `cap_dac_override+ep` on `IdeaShareRvrsCtl`, reloads `udev` & `firewalld` | `sudo`, `setcap`, `udevadm`, `firewall-cmd` |
| [uninstall-fedora.sh](../../uninstall-fedora.sh) | Clean uninstaller | Stops running processes, removes `/opt/apps/com.huawei.ideashare`, `/usr/bin/ideashare*` symlinks, `.desktop` files, icons, `udev` rule, and `firewalld` service XML | `sudo` |

---

## Native C Sources & Version Scripts (`src/`)

| File | Exact Purpose | Inputs / Outputs / Responsibilities | Critical Dependencies |
| :--- | :--- | :--- | :--- |
| [src/wayland_capture_bridge.c](../../src/wayland_capture_bridge.c) | **Wayland + Portal + PipeWire** bridge, UDP socket tuning & telemetry (`libpwcap.so.0`) | Interposes `XGetImage`, `XShmGetImage`, `XShmDetach`, `XCloseDisplay`, and `setsockopt` (`SO_SNDBUF >= 524288` for `SOCK_DGRAM`); double-buffered `g_frame_buf[2]` + LUT; `O_CLOEXEC`/`FD_CLOEXEC`; JSONL telemetry (`pw_fps`, `xshm_fps`, `xshm_dt_avg_us`, EMA `xshm_jitter_max_us`, `udp2222_sendq`, `net_iface`, `net_tx_drops`) to `~/.log/com.huawei.ideashare/telemetry.log` | `libdbus-1.so.3`, `libpipewire-0.3.so.0`, `libX11.so.6`, `libXext.so.6`, `xdg-desktop-portal` |
| [src/stdcxx_once_compat.c](../../src/stdcxx_once_compat.c) | GCC 10 non-TLS `std::call_once` ABI compatibility | Provides `_ZSt14__once_functor`, `_ZSt16__get_once_mutexv`, `_ZSt27__set_once_functor_lock_ptr...` required by `libidea_video_{master,vlink}.so` | `libpwcap.map` (`GLIBCXX_3.4.11/12`), Fedora `__once_proxy` |
| [src/libpwcap.map](../../src/libpwcap.map) | ELF version script for `libpwcap.so.0` | Exports `PWCAP_1.0`, `GLIBCXX_3.4.11`/`3.4.12`, and `setsockopt` (`GLIBC_2.2.5`), hiding internal symbols | GNU `ld` |
| [src/pulsecommon_shim.c](../../src/pulsecommon_shim.c) | `libpulsecommon-2.34.so` shim over **PipeWire-PulseAudio** (`PULSE_0`) | Quotes `device.description` on `module-null-sink`/`module-virtual-source` (`IdeaLoop.speaker`); synthesizes `device.form_factor="internal"` for ALSA/UCM2 DMICs; protects `alsa_input.*`/`IdeaUltra` in `pa_simple_new()`; logs with `"ae"` (`O_CLOEXEC`) | `libpulse.so.0`, `libpulse-simple.so.0`, `pulsecommon.map` |
| [src/pulsecommon.map](../../src/pulsecommon.map) | ELF version script for `libpulsecommon-2.34.so` | Exports the 5 PulseAudio hooks under `PULSE_0` symbol version required by upstream `.dynsym` | GNU `ld` |
| [src/ideashare_key_app.c](../../src/ideashare_key_app.c) | Native `IdeaShareKey` companion for USB HID `12d1:f001` | Probes `/sys/bus/usb/devices/*` (`bInterfaceClass==03`) + R/W `/dev/bus/usb/BBB/DDD`; 500 ms hotplug monitor thread with desktop alerts; `--check-usb` exit `1` when absent; `logLevel=1` default; `pipe2(..., O_CLOEXEC)` & FD cleanup before `execv`; `sigaction` + `StopPlay()` + `_exit(0)` | `libusb-1.0.so.0`, `libpwcap.so.0`, `libXrandr.so.2`, `pactl`, `99-huawei-ideashare.rules` |

---

## Patching & Diagnostic Tools (`tools/`)

| File | Exact Purpose | Inputs / Outputs / Responsibilities | Critical Dependencies |
| :--- | :--- | :--- | :--- |
| [tools/patch_elf_fedora.py](../../tools/patch_elf_fedora.py) | Pure-Python ELF64 binary patcher | In-place patching of `PT_INTERP` (`--set-interp`), `DT_RPATH`/`DT_RUNPATH` (`--set-rpath`), `DT_NEEDED` (`--replace-needed`, `--promote-needed`), `.rodata` (`--replace-cstr`), and virtual-address opcodes (`--patch-vaddr VADDR:OLDHEX:NEWHEX`) | Python 3 stdlib |
| [tools/ideashare-diag.sh](../../tools/ideashare-diag.sh) | Environment, GPU/VA-API/NVENC, ultrasonic, VLAN & UDP `2222` diagnostics (`ideashare-diag`) | Inspects Wayland/portal, GPU readiness (`vainfo`, `libnvidia-encode.so.1`, `H264SwEncoder`), 18–22 kHz mic & DSP filters (`rnnoise`/`easyeffects`/`echo-cancel`), physical vs virtual/VPN NICs (`tailscale0`, `vmnet*`), VLAN vs ultrasonic topology, `ss -unpi` UDP `2222`, `iw power_save`, USB `12d1:f001`, telemetry, and `firewalld` (`--fix-firewall`) | `iproute`, `pciutils`, `pipewire-utils`, `libva-utils`, `firewalld`, `systemd` |

---

## Packaging, Launchers & System Rules (`packaging/`)

| File | Exact Purpose | Inputs / Outputs / Responsibilities | Critical Dependencies |
| :--- | :--- | :--- | :--- |
| [packaging/com.huawei.ideashare.spec](../../packaging/com.huawei.ideashare.spec) | Official Fedora RPM spec (`Release: 6.fedora%{?dist}`) | Declares Fedora `Requires` (incl. `libva-utils`), packages local `dist/`, configures capabilities, `udev`, and `firewalld` in `%post` | `rpmbuild`, `dnf` |
| [packaging/ideashare.sh](../../packaging/ideashare.sh) | CLI launcher (`/usr/bin/ideashare`) | Auto-detects Wayland (`IDEASHARE_WAYLAND_CAPTURE=1`), preserves XWayland `DISPLAY`, starts `reverse_detect.sh` on X11, launches Qt with `QT_QPA_PLATFORM=xcb` | `files/bin/IdeaShare` |
| [packaging/ideashare-key.sh](../../packaging/ideashare-key.sh) | CLI launcher (`/usr/bin/ideashare-key`) | Auto-detects Wayland, sets `LD_LIBRARY_PATH=${KEY_DIR}/lib` and `QT_PLUGIN_PATH`, launches `key/bin/IdeaShareKey` | `key/bin/IdeaShareKey` |
| [packaging/reverse_detect.sh](../../packaging/reverse_detect.sh) | Reverse-control socket helper (`/tmp/.ideashare_socket`) | Creates Unix socket for reverse touch/mouse control in X11 sessions | `IdeaShareRvrsCtl` |
| [packaging/99-huawei-ideashare.rules](../../packaging/99-huawei-ideashare.rules) | `udev` USB/HID/uinput rules | Grants `0666`/`uaccess` non-root permissions for USB HID `12d1:f001`, `hidraw`, and `/dev/uinput` | `systemd-udevd` |
| [packaging/ideashare-firewalld.xml](../../packaging/ideashare-firewalld.xml) | `firewalld` service definition (`ideashare`) | Opens `4999/tcp`, `1444/tcp`, `13333/udp`, `51003/udp`, `5353/udp`, and `igmp` | `firewalld` |
| [packaging/com.huawei.ideashare.desktop](../../packaging/com.huawei.ideashare.desktop) | GNOME/KDE desktop entry template for IdeaShare | Launches `/opt/apps/com.huawei.ideashare/files/bin/ideashare.sh` | `desktop-file-utils` |
| [packaging/com.huawei.ideashare-key.desktop](../../packaging/com.huawei.ideashare-key.desktop) | GNOME/KDE desktop entry template for IdeaShare Key | Launches `/opt/apps/com.huawei.ideashare/key/bin/ideashare-key.sh` in terminal | `desktop-file-utils` |

---

## Runtime Installation Layout on Fedora (`/opt/apps/com.huawei.ideashare/` & `/usr/`)
*(Generated locally on the user's system from their official `.deb` archives; never stored in Git.)*

- `/opt/apps/com.huawei.ideashare/files/` — Main client **v7.06.1.83** (`files/config/` kept intact for signature checks).
- `/opt/apps/com.huawei.ideashare/key/` — Isolated **v7.06.1.03** runtime for **IdeaShare Key** (`key/bin/IdeaShareKey`, `key/lib/`, `key/config/` with `log_config.xml` tuned to `1048576`/`524288`).
- `/usr/bin/{ideashare,ideashare-key,ideashare-diag}`, `/usr/lib/firewalld/services/ideashare.xml`, and `/etc/udev/rules.d/99-huawei-ideashare.rules`.
