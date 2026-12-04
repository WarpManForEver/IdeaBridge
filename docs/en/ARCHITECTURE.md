# Technical Architecture — IdeaLinux on Fedora Linux

> 🌐 **Language:** **English** | [Español](../es/ARCHITECTURE.md) · 📖 [README](./README.md) · 🗺️ [File Map](./FILE_MAP.md)

## 1. Target Environment Profile (Verified on Fedora 45)
- **Graphical session:** Native Wayland (GNOME + `xdg-desktop-portal-gnome`, or KDE Plasma Wayland) with XWayland (`QT_QPA_PLATFORM=xcb`).
- **Typical hybrid laptop GPU:** AMD Radeon 680M iGPU (Mesa `radeonsi`, VP9/AV1 VLD only without Mesa freeworld) + NVIDIA GeForce RTX 4050 Mobile dGPU (`libnvidia-encode.so.1`). Huawei's bundled H.264 codec (`libidea_video_h264se.so`, `H264SwEncoder`) encodes exclusively on CPU (`CheckIsSupportH264Hw` has no VA-API/NVENC backend in the proprietary Linux binary).
- **Audio:** PipeWire + WirePlumber + `pipewire-pulseaudio` (virtual sink `IdeaLoop.speaker` and monitor `IdeaLoop.speaker.monitor` working via `pa_simple_new()`).
- **Networking & USB:** `NetworkManager`, `avahi-daemon`, `firewalld`, and `udev` rules for USB HID dongle `12d1:f001`.

---

## 2. Dual Runtime Isolation (`files/` vs. `key/`)
The Projection Code client (`7.06.1.83`) and IdeaShare Key SDK (`7.06.1.03`) differ in their XML video/audio schemas:

- **`/opt/apps/com.huawei.ideashare/files/` (`v7.06.1.83`)**:
  - `files/config/` keeps `terminal="200"`, `chip="IdeaShare"`, `in_port id="97"`, `needInit="0"` — preserved byte-for-byte relative to the original `.deb` package (`verifysignature`).
- **`/opt/apps/com.huawei.ideashare/key/` (`v7.06.1.03`)**:
  - `key/config/` uses the full UOS `7.06.1.03` config tree (`terminal="15"`, `chip="HI3751V900"`, `CASTIN port="82"`, `QMSG/QSDE/QSEE/QIDE` queues with `needInit="1"`).
  - In `key/config/log_config.xml`, `<cacheSize>` entries are set to **`1048576`** (base) and **`524288`** (modules) to satisfy `ParseOneLogBaseInfo` bounds in `libidea_om_log_server.so` (`131072 <= cacheSize <= 1048576`), eliminating `ParseOneLogBaseInfo fail:1` / `GetLogCfgFromXml fail` / `PogTaskMain fail:1`.
  - `libidea_om_cust_util.so`, `libidea_om_log_server.so`, and `libidea_audio_engine.so` are `.rodata`-patched (`--replace-cstr`) to read `/opt/apps/com.huawei.ideashare/key/config`.

---

## 3. Wayland Capture, 30 FPS Unlock, Network & Telemetry Pipeline (`libpwcap.so.0`)
1. `libpwcap.so.0` is promoted to `DT_NEEDED[0]` in `IdeaShare`, `IdeaShareKey`, `libidea_video_{vlink,master}.so`, `libidea_socket.so`, and `libidea_mediaprocess_server.so`.
2. **30.0 FPS Unlock in `X11ScreenCapturer::CaptureThreadFunc`:** The upstream binary hardcoded a `0x2faf080` ns interval (**20.0 FPS**) and only computed `1,000,000,000 / requested_fps` when `IsKirinCpu()` / `IsTargetCpu()` returned true. Using `patch_elf_fedora.py --patch-vaddr`, local builds patch:
   - `files/lib/libidea_video_vlink.so` @ `0x1a271c`: `74 0d` → `90 90` (`NOP`).
   - `key/lib/libidea_video_vlink.so` @ `0xbf21d`: `0f 85 98 01 00 00` → `90 × 6` (`NOP`).
3. **Non-blocking Startup & Hybrid Negotiation:** `XShmGetImage()` spawns `wayland_portal_thread()` to negotiate `org.freedesktop.portal.ScreenCast` (`PR_SET_DUMPABLE=1` + `setcap -r`), requests `SPA_DATA_MemPtr | SPA_DATA_MemFd` (avoiding unreadable tiled DMA-BUF surfaces on NVIDIA dGPUs), and scales via precomputed horizontal LUT (`g_scale_xlut`) from the double-buffered `g_frame_buf[2]`.
4. **EMA Jitter, UDP `2222` `SO_SNDBUF`, and Zero FD Leaks:**
   - **EMA Jitter:** `xshm_jitter_max_us` measures instantaneous deviation against `ema_dt_us = (ema_dt_us * 7 + dt_us) / 8`, alongside `xshm_dt_avg_us` and `xshm_dt_max_us`.
   - **UDP `2222` Queue & TX Drops:** Telemetry samples `/proc/net/udp` (`udp2222_sendq`) and the default-route physical NIC via `/proc/net/route` + `/sys/class/net/<iface>/statistics/tx_dropped` (`net_iface`, `net_tx_drops`, `net_tx_drop_delta`), ignoring virtual adapters (`lo`, `tailscale*`, `vmnet*`, `docker*`, `virbr*`, `veth*`, `br-*`).
   - **`setsockopt@GLIBC_2.2.5` (`libpwcap.map`):** Intercepts `SO_SNDBUF` on `SOCK_DGRAM` sockets and enforces at least `IDEASHARE_UDP_SNDBUF` (`524288` bytes) to mitigate RTP UDP TX buffer overflows.
   - **Preventing FD Leaks to `vmstat`:** All log handles, `memfd` buffers, PipeWire FDs (`FD_CLOEXEC` / `F_DUPFD_CLOEXEC`), and pipes (`pipe2(..., O_CLOEXEC)` + closing FDs `>=3` before `execv` in `IdeaShareKey`) prevent child tools such as `vmstat 1 2` from inheriting leaked descriptors.

---

## 4. Lifecycle Stability & Real USB Hotplug (`IdeaShareKey`)
- **Zero-False-Positive Physical Detection:** `probe_usb_key_in_dir()` scans `/sys/bus/usb/devices/*` for `idVendor=12d1`, `idProduct=f001` with HID interface `bInterfaceClass == 03`, and verifies real R/W access on `/dev/bus/usb/BBB/DDD` (plus `libusb_open_device_with_vid_pid`). `--check-usb` returns exit code `1` when the dongle is absent or lacks permissions.
- **USB Hotplug Monitor (`500 ms`):** `usb_hotplug_monitor_thread` tracks real-time insertion/removal, logs state transitions, and emits desktop notifications via `notify-send`.
- **Clean Shutdown & Logs:** Default `logLevel = 1` (ERROR) prevents `plog_custom.c:757` (>80% shared cache) overflow; `sigaction` without `SA_RESTART` restores the default PipeWire sink, calls `IdeaShareKeyStopPlay()`, and exits via `_exit(0)` without C++ destructor/dlclose races.

---

## 5. PipeWire-PulseAudio (`libpulsecommon-2.34.so`) & Multi-VLAN Discovery
- Promoted to `DT_NEEDED[0]` with `PULSE_0` symbol versioning in `libidea_audio_dev_monitor.so` and `libidea_audio_halai.so` (`files/lib/` and `key/lib/`).
- **`module-null-sink` / `module-virtual-source`:** Quotes `device.description="..."` and appends `rate=48000 channels=2` while keeping `IdeaLoop.speaker` / `IdeaLoop.speaker.monitor` routing intact.
- **Ultrasonic Discovery (`FindPaInternalSource`):** `pa_proplist_gets("device.form_factor")` synthesizes `"internal"` by inspecting `media.class`/`node.name` as well as `alsa.card`, `device.api`, `device.bus`, `device.product.name`, and `device.profile.description` (handling cases where `pipewire-pulse` omits SPA attributes), while always excluding `Audio/Sink`, HDMI, DisplayPort, monitors, virtual devices, USB, Bluetooth, and `Idea*` nodes. `pa_simple_new()` guards physical mic capture (`alsa_input.*`, `IdeaUltra`) from falling back to speaker monitors.
- **Network Discovery Topology:** IdeaShare Linux `7.06.1.83` has no BLE/BlueZ support; `libidea_om_devm_server.so` filters out virtual interfaces (`docker`, `veth`, `vmnet`, `virbr`, `vnet`). Across different L3 VLANs only ultrasonic discovery (18–22 kHz) operates automatically; within the same L2 VLAN, mDNS (`5353/udp`) and UDP broadcast (`13333/udp`) operate alongside `4999/tcp`, `1444/tcp`, `51003/udp`, and `igmp` via `/usr/lib/firewalld/services/ideashare.xml`.
