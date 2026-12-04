# IdeaLinux

> 🌐 **Language:** **English** | [Español](../es/README.md) · 📖 [Technical Architecture](./ARCHITECTURE.md) · 🗺️ [File Map](./FILE_MAP.md) · 📄 [License (MIT)](../../LICENSE)

![IdeaLinux client running natively on Fedora GNOME Wayland](../../assets/Image2.png)

![IdeaShare and IdeaShare Key launchers in Fedora GNOME](../../assets/Image1.png)

> [!WARNING]
> This project was created using Generative AI tools, as it was built to avoid relying on other operating systems such as Windows. You may use it for personal use; however, I am not responsible for any damages caused or any other liabilities arising from its use.
>
> If you would like to submit a Pull Request to improve the project, feel free to do so—contributions are welcome. However, please note that proposed changes must be tested on real projectors/displays and may take some time to be accepted, since I can currently only run hardware tests at university.

---

**IdeaLinux** is an independent, open-source community compatibility layer and Fedora packaging toolchain enabling users to run the official **Huawei IdeaShare** (`v7.06.1.83`) and **Huawei IdeaShare Key** (`v7.06.1.03`) clients natively on **Fedora Linux (`x86_64`)** across **Wayland + PipeWire**, **X11**, and hybrid **AMD + NVIDIA** laptops.

> **Important:** This repository contains **only original compatibility shims, ELF patching tools, packaging definitions, and documentation**. It does **not** include or redistribute any proprietary Huawei binaries, libraries, icons, XML SDK configs, or `.deb` installers.

---

## Verified Capabilities & Features

- **Native Wayland & X11 Screen Capture Bridge (`libpwcap.so.0`)**
  - Interposes root X11 capture APIs (`XGetImage`, `XShmGetImage`, `XShmDetach`, `XCloseDisplay`) and bridges them cleanly to `org.freedesktop.portal.ScreenCast` + PipeWire (`SPA_DATA_MemPtr | SPA_DATA_MemFd`) on hybrid GPUs.
  - Lock-minimal double buffering (`g_frame_buf[2]`), fast horizontal LUT scaling, `O_CLOEXEC`/`FD_CLOEXEC` bridge descriptors (preventing FD leaks into `vmstat`), and asynchronous D-Bus portal setup.
  - **30.0 FPS Capture Unlock:** Binary-patches `X11ScreenCapturer::CaptureThreadFunc` in local builds of `libidea_video_vlink.so` to bypass the 20.0 FPS (`50 ms`) Kirin-only ceiling on `x86_64`.
- **Network & RTP UDP `2222` Optimization**
  - Interposes `setsockopt` (`GLIBC_2.2.5`) to raise `SO_SNDBUF` on `SOCK_DGRAM` RTP sockets to at least `524288` bytes (`IDEASHARE_UDP_SNDBUF`).
  - Tracks active physical NIC TX drops (`net_iface`, `net_tx_drops`) while excluding virtual/VPN interfaces (`tailscale*`, `vmnet*`, `docker*`, `virbr*`, `veth*`, `br-*`).
- **PipeWire-PulseAudio Bridge & Ultrasonic Discovery (`libpulsecommon-2.34.so`)**
  - Exports versioned `PULSE_0` symbols at `DT_NEEDED[0]`.
  - Preserves virtual speaker mirroring (`IdeaLoop.speaker` / `IdeaLoop.speaker.monitor` via `pa_simple_new`) and quotes `device.description` for `pipewire-pulse`.
  - Synthesizes `device.form_factor="internal"` in `pa_proplist_gets()` for integrated ALSA/WirePlumber UCM2 DMICs (unblocking 18–22 kHz ultrasonic discovery) and guards physical `alsa_input.*` mics from monitor fallback.
- **Huawei IdeaShare Key USB HID `12d1:f001` (`IdeaShareKey`)**
  - Isolates `v7.06.1.03` config (`key/config/`) from `v7.06.1.83` (`files/config/`).
  - Probes `/sys/bus/usb/devices/*` (`bInterfaceClass == 03`) and `/dev/bus/usb` R/W access (`--check-usb`), monitors USB hotplug every `500 ms` with desktop notifications, keeps `log_config.xml` buffers within validated bounds (`1048576` / `524288`), and performs clean `sigaction` + `StopPlay()` + `_exit(0)` shutdown.
- **Hybrid GPU Readiness (AMD Radeon + NVIDIA GeForce)**
  - Verified on **AMD Radeon 680M (iGPU)** + **NVIDIA GeForce RTX 4050 Mobile (dGPU)** on Fedora 45 GNOME Wayland.
  - Note: Huawei's proprietary Linux codec (`libidea_video_h264se.so` / `H264SwEncoder`) performs CPU software H.264 encoding (no VA-API/NVENC backend exists in Huawei's binary). `ideashare-diag` checks host VA-API (`vainfo`) and NVIDIA NVENC (`libnvidia-encode.so.1`) readiness.
- **Diagnostics & Telemetry (`ideashare-diag`)**
  - Built-in diagnostics for graphical session, GPUs, 18–22 kHz ultrasonic mic & PipeWire DSP filters, VLAN/virtual NICs, UDP `2222`, USB `12d1:f001`, `firewalld` (`--fix-firewall`), and JSONL telemetry (`~/.log/com.huawei.ideashare/telemetry.log`).

---

## Prerequisites (Bring Your Own Official Vendor Packages)

1. **Fedora Linux (`x86_64`)** running Wayland (`xdg-desktop-portal` + PipeWire) or X11.
2. **Official Huawei Packages (Downloaded directly by you from Huawei's official website):**
   - `com.huawei.ideashare_7.06.1.83_amd64.deb` (Official IdeaShare Linux client)
   - `uos_x86_64.deb` (Official `7.06.1.03` package providing the IdeaShare Key SDK)
   > Proprietary vendor archives are **not** included here. Store them outside the repo or in a `.gitignore`-excluded directory (`../` or `vendor/`).
3. **Fedora Build & Runtime Packages:**

```bash
sudo dnf install \
  gcc python3 binutils tar rpm-build \
  pipewire-libs pipewire-pulseaudio pulseaudio-libs pipewire-utils xdg-desktop-portal \
  dbus-libs libusb1 libX11 libXext libXdmcp libXfixes libXinerama libXrandr libXrender \
  libxcb xcb-util-wm xcb-util-image xcb-util-keysyms xcb-util-renderutil xcb-util \
  libxkbcommon libxkbcommon-x11 fontconfig freetype expat zlib-ng-compat \
  sqlite-libs cjson libsndfile desktop-file-utils libcap iproute pciutils libva-utils
```

---

## Project Structure

See [FILE_MAP.md](./FILE_MAP.md) for the complete file inventory and [ARCHITECTURE.md](./ARCHITECTURE.md) for internal runtime details. Key paths from repository root:
- Root entrypoints: [`README.md`](../../README.md), [`LICENSE`](../../LICENSE), [`.gitignore`](../../.gitignore), [`build-fedora-port.sh`](../../build-fedora-port.sh), [`build-rpm.sh`](../../build-rpm.sh), [`install-fedora.sh`](../../install-fedora.sh), [`uninstall-fedora.sh`](../../uninstall-fedora.sh).
- Cover screenshots: [`assets/`](../../assets/Image2.png) (`Image2.png`, `Image1.png`).
- Native C/ELF sources: [`src/`](../../src/wayland_capture_bridge.c), [`tools/`](../../tools/patch_elf_fedora.py), [`packaging/`](../../packaging/com.huawei.ideashare.spec).
- Bilingual docs: [`docs/en/`](./README.md) and [`docs/es/`](../es/README.md).

---

## Installation, Permissions & Execution

### 1. Build Locally from Your Official `.deb` Archives
```bash
# Option A: Build & install native RPM (expects vendor .deb archives in parent directory ../)
./build-rpm.sh
sudo dnf upgrade --refresh ./rpms/x86_64/com.huawei.ideashare-7.06.1.83-*.rpm

# Option B: Pass explicit external paths to build-fedora-port.sh and install directly
./build-fedora-port.sh /path/to/com.huawei.ideashare_7.06.1.83_amd64.deb /path/to/uos_x86_64.deb
sudo ./install-fedora.sh
```

### 2. Configure USB (`udev`), Firewall (`firewalld`), and Optional Codecs
- **USB Access (`udev`):** Deploys `/etc/udev/rules.d/99-huawei-ideashare.rules` (`uaccess` + `0666` on `12d1:f001` and `uinput`). Replug the USB Key dongle after installing.
- **Firewall (`firewalld`):** Opens `4999/tcp`, `1444/tcp`, `13333/udp`, `51003/udp`, `5353/udp`, and `igmp`. Run `sudo ideashare-diag --fix-firewall` if needed.
- **Optional System Codecs:** For hardware VA-API/NVENC in other system apps, install `mesa-va-drivers-freeworld` / `nvidia-vaapi-driver` from RPM Fusion.

### 3. Run IdeaLinux
```bash
ideashare                    # GUI client (Projection Code, LAN & Ultrasonic discovery)
ideashare-key                # Interactive IdeaShare Key USB dongle transmitter
ideashare-key --check-usb    # Verify 12d1:f001 HID presence & permissions (0=OK, 1=missing/no access)
ideashare-key --daemon       # Run IdeaShare Key in background
ideashare-diag               # Run full system, GPU, PipeWire & network diagnostics
```

---

## Telemetry & Troubleshooting

- **Performance Telemetry:** While sharing under Wayland, metrics are logged to `~/.log/com.huawei.ideashare/telemetry.log`. Tuning knobs: `IDEASHARE_PWCAP_FPS=30`, `IDEASHARE_UDP_SNDBUF=524288`, `IDEASHARE_TELEMETRY=1`, `IDEASHARE_TELEMETRY_INTERVAL_SEC=5`, `IDEASHARE_ULTRASOUND_MIC_FIX=1`, `IDEASHARE_KEY_LOG_LEVEL=1`, `IDEASHARE_WAYLAND_CAPTURE=0`.
- **Cross-VLAN / Nearby Discovery:** Huawei's Linux client does not implement BLE/BlueZ. On the same L2 VLAN, mDNS (`5353/udp`) and UDP broadcast (`13333/udp`) work automatically; across L3-routed VLANs without an mDNS reflector, **only 18–22 kHz Ultrasonic Discovery** works automatically (ensure your internal DMIC runs at `>= 48000 Hz` without noise suppression DSP in `ideashare-diag` section `[3]`, or enter the room display's projection code manually).
- **Wayland ScreenCast Black Screen / Permissions:** Ensure `xdg-desktop-portal` + your desktop backend (`xdg-desktop-portal-gnome` / `xdg-desktop-portal-kde`) are running and `/opt/apps/com.huawei.ideashare/files/bin/IdeaShare` has no Linux file capabilities (`setcap -r`).

---

## License

All original source code, shims, scripts, packaging files, and documentation in this repository are licensed under the **MIT License** — see [LICENSE](../../LICENSE).

---

## Legal & Trademark Disclaimer

**IdeaLinux** is an independent, community-developed compatibility project created solely for Fedora Linux interoperability. It is **not affiliated with, endorsed by, sponsored by, or supported by Huawei Technologies Co., Ltd.** References to third-party marks ("Huawei", "IdeaShare", "IdeaHub", "IdeaShare Key") are strictly nominative to identify compatibility. No proprietary Huawei software, binaries, libraries, or icons are included or redistributed here; users must obtain official packages directly from Huawei.
