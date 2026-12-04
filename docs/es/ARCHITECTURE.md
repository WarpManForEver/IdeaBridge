# Arquitectura Técnica — IdeaLinux en Fedora Linux

> 🌐 **Idioma:** [English](../en/ARCHITECTURE.md) | **Español** · 📖 [README](./README.md) · 🗺️ [Mapa de Archivos](./FILE_MAP.md)

## 1. Perfil de Entorno Objetivo (Verificado en Fedora 45)
- **Sesión gráfica:** Wayland nativo (GNOME + `xdg-desktop-portal-gnome`, o KDE Plasma Wayland) con XWayland (`QT_QPA_PLATFORM=xcb`).
- **GPU híbrida típica (laptop):** iGPU AMD Radeon 680M (Mesa `radeonsi`, solo VP9/AV1 VLD sin Mesa freeworld) + dGPU NVIDIA GeForce RTX 4050 Mobile (`libnvidia-encode.so.1`). El códec H.264 incluido en Huawei Linux (`libidea_video_h264se.so`, `H264SwEncoder`) opera exclusivamente por CPU (`CheckIsSupportH264Hw` no tiene backend VA-API/NVENC en el binario propietario).
- **Audio:** PipeWire + WirePlumber + `pipewire-pulseaudio` (sink virtual `IdeaLoop.speaker` y monitor `IdeaLoop.speaker.monitor` funcionando vía `pa_simple_new()`).
- **Red y USB:** `NetworkManager`, `avahi-daemon`, `firewalld`, reglas `udev` para dongle HID `12d1:f001`.

---

## 2. Aislamiento Dual de Runtimes (`files/` vs. `key/`)
Los binarios de código de proyección (`7.06.1.83`) y de la llave transmisora (`7.06.1.03`) difieren en su esquema XML de video/audio:

- **`/opt/apps/com.huawei.ideashare/files/` (`v7.06.1.83`)**:
  - `files/config/` mantiene `terminal="200"`, `chip="IdeaShare"`, `in_port id="97"`, `needInit="0"` — preservado byte a byte sin cambios respecto al `.deb` original (`verifysignature`).
- **`/opt/apps/com.huawei.ideashare/key/` (`v7.06.1.03`)**:
  - `key/config/` usa el árbol completo de UOS `7.06.1.03` (`terminal="15"`, `chip="HI3751V900"`, `CASTIN port="82"`, colas `QMSG/QSDE/QSEE/QIDE` con `needInit="1"`).
  - En `key/config/log_config.xml`, los `<cacheSize>` están ajustados a **`1048576`** (base) y **`524288`** (módulos) para respetar el rango validado por `ParseOneLogBaseInfo` en `libidea_om_log_server.so` (`131072 <= cacheSize <= 1048576`), eliminando `ParseOneLogBaseInfo fail:1` / `GetLogCfgFromXml fail` / `PogTaskMain fail:1`.
  - `libidea_om_cust_util.so`, `libidea_om_log_server.so` y `libidea_audio_engine.so` están parcheados en `.rodata` (`--replace-cstr`) para leer `/opt/apps/com.huawei.ideashare/key/config`.

---

## 3. Pipeline de Captura Wayland, 30 FPS, Red y Telemetría (`libpwcap.so.0`)
1. `libpwcap.so.0` está promovido a `DT_NEEDED[0]` en `IdeaShare`, `IdeaShareKey`, `libidea_video_{vlink,master}.so`, `libidea_socket.so` y `libidea_mediaprocess_server.so`.
2. **Desbloqueo de 30.0 FPS en `X11ScreenCapturer::CaptureThreadFunc`:** El binario original fijaba `0x2faf080` ns (**20.0 FPS**) y solo calculaba `1,000,000,000 / requested_fps` si `IsKirinCpu()` / `IsTargetCpu()` devolvía verdadero. Mediante `patch_elf_fedora.py --patch-vaddr`, en compilaciones locales se parchean:
   - `files/lib/libidea_video_vlink.so` @ `0x1a271c`: `74 0d` → `90 90` (`NOP`).
   - `key/lib/libidea_video_vlink.so` @ `0xbf21d`: `0f 85 98 01 00 00` → `90 × 6` (`NOP`).
3. **Arranque sin bloqueos y negociación híbrida:** `XShmGetImage()` lanza `wayland_portal_thread()` para negociar `org.freedesktop.portal.ScreenCast` (`PR_SET_DUMPABLE=1` + `setcap -r`), solicita `SPA_DATA_MemPtr | SPA_DATA_MemFd` (evitando DMA-BUF tiled ilegibles en dGPU NVIDIA) y escala vía LUT (`g_scale_xlut`) desde double-buffer `g_frame_buf[2]`.
4. **Jitter real (EMA), UDP `2222` `SO_SNDBUF` y Cero FD leaks:**
   - **Jitter EMA:** `xshm_jitter_max_us` mide desviación instantánea respecto a `ema_dt_us = (ema_dt_us * 7 + dt_us) / 8`, junto con `xshm_dt_avg_us` y `xshm_dt_max_us`.
   - **Cola UDP `2222` y Drops TX:** La telemetría consulta `/proc/net/udp` (`udp2222_sendq`) y la ruta por defecto física en `/proc/net/route` + `/sys/class/net/<iface>/statistics/tx_dropped` (`net_iface`, `net_tx_drops`, `net_tx_drop_delta`), ignorando interfaces virtuales (`lo`, `tailscale*`, `vmnet*`, `docker*`, `virbr*`, `veth*`, `br-*`).
   - **`setsockopt@GLIBC_2.2.5` (`libpwcap.map`):** Intercepta `SO_SNDBUF` en sockets `SOCK_DGRAM` elevándolo al menos a `IDEASHARE_UDP_SNDBUF` (`524288` bytes) para reducir desbordamientos UDP en el envío RTP.
   - **Prevención de fuga de FDs hacia `vmstat`:** Todo descriptor de log, `memfd`, PipeWire FD (`FD_CLOEXEC` / `F_DUPFD_CLOEXEC`) y pipe (`pipe2(..., O_CLOEXEC)` + cierre preventivo de FDs `>=3` antes de `execv` en `IdeaShareKey`) impide heredar FDs en subprocesos como `vmstat 1 2`.

---

## 4. Ciclo de Vida y Hotplug Real (`IdeaShareKey`)
- **Detección física real (sin falsos positivos):** `probe_usb_key_in_dir()` recorre `/sys/bus/usb/devices/*` buscando `idVendor=12d1`, `idProduct=f001` con interfaz HID `bInterfaceClass == 03` y valida acceso R/W en `/dev/bus/usb/BBB/DDD` (y `libusb_open_device_with_vid_pid`). `--check-usb` retorna `1` si el dongle está ausente o sin permisos.
- **Monitor Hotplug USB (500 ms):** `usb_hotplug_monitor_thread` detecta inserción/extracción en tiempo real, registra eventos y notifica al escritorio mediante `notify-send`.
- **Logs y apagado limpio:** `logLevel = 1` (ERROR) por defecto previene el overflow >80% en `plog_custom.c:757`; `sigaction` sin `SA_RESTART` restaura PipeWire, ejecuta `IdeaShareKeyStopPlay()` y termina con `_exit(0)` sin carreras de memoria.

---

## 5. Audio PipeWire-PulseAudio (`libpulsecommon-2.34.so`) y Descubrimiento Multi-VLAN
- Promovido a `DT_NEEDED[0]` con versionado de símbolos `PULSE_0` en `libidea_audio_dev_monitor.so` y `libidea_audio_halai.so` (`files/lib/` y `key/lib/`).
- **`module-null-sink` / `module-virtual-source`:** Entrecomilla `device.description="..."` y añade `rate=48000 channels=2` manteniendo intacto el enrutamiento `IdeaLoop.speaker` / `IdeaLoop.speaker.monitor`.
- **Descubrimiento ultrasónico (`FindPaInternalSource`):** `pa_proplist_gets("device.form_factor")` sintetiza `"internal"` leyendo no solo `media.class`/`node.name`, sino también `alsa.card`, `device.api`, `device.bus`, `device.product.name` y `device.profile.description` (para casos donde `pipewire-pulse` omite atributos SPA), excluyendo siempre `Audio/Sink`, HDMI, DisplayPort, monitores, virtuales, USB, Bluetooth e `Idea*`. En `pa_simple_new()` protege la captura de micrófonos físicos (`alsa_input.*`, `IdeaUltra`) sin desviarlos al monitor de speaker.
- **Topología de red y descubrimiento:** IdeaShare Linux `7.06.1.83` no tiene soporte BLE/BlueZ; `libidea_om_devm_server.so` filtra interfaces virtuales (`docker`, `veth`, `vmnet`, `virbr`, `vnet`). Entre VLANs L3 diferentes solo opera el ultrasonido (18–22 kHz); en misma VLAN L2 operan mDNS (`5353/udp`) y broadcast UDP (`13333/udp`), permitidos junto con `4999/tcp`, `1444/tcp`, `51003/udp` e `igmp` por `/usr/lib/firewalld/services/ideashare.xml`.
