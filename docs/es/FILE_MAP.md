# Mapa de Estructura del Proyecto — IdeaLinux

> 🌐 **Idioma:** [English](../en/FILE_MAP.md) · **Español** · 📖 [README](./README.md) · 🏛️ [Arquitectura](./ARCHITECTURE.md)

Este documento describe cada directorio y archivo rastreado del proyecto de compatibilidad **IdeaLinux** para **Fedora Linux (`x86_64`)** (`Release 6`), incluyendo sus entradas, salidas y dependencias críticas.

---

## Directorio Raíz (`/`)

| Ruta | Propósito exacto | Entradas / Salidas | Dependencias críticas |
| :--- | :--- | :--- | :--- |
| [README.md](../../README.md) | Portada principal de GitHub (inglés) con capturas y alerta `> [!WARNING]` | Enlaza a `docs/es/README.md`, `docs/en/*`, `LICENSE` | GitHub Flavored Markdown |
| [LICENSE](../../LICENSE) | Licencia MIT estándar (`Copyright (c) 2026 IdeaLinux Contributors`) | Cubre todo el código fuente, scripts y documentación original de IdeaLinux | Ninguna |
| [.gitignore](../../.gitignore) | Política estricta de exclusión Git | Bloquea `dist/`, `rpms/`, `*.log`, `*.deb`, `*.rpm`, compilados `.so`/`.o`/`.pyc` preservando `assets/*.png` | Git |
| [assets/Image1.png](../../assets/Image1.png) | Captura de portada de lanzadores en Fedora GNOME (`IdeaShare`, `IdeaShare Key`) | Mostrada en `README.md` y `docs/*/README.md` | PNG (`1914x920`) |
| [assets/Image2.png](../../assets/Image2.png) | Captura de portada del cliente IdeaShare ejecutándose nativamente en Fedora GNOME Wayland | Mostrada en `README.md` y `docs/*/README.md` | PNG (`1914x1047`) |
| `docs/en/` · `docs/es/` | Documentación técnica bilingüe (`README.md`, `ARCHITECTURE.md`, `FILE_MAP.md`) | Documentos sincronizados en inglés y español | Markdown |

---

## Scripts Locales de Construcción, Instalación y Empaquetado (Raíz)

| Archivo | Propósito exacto | Entradas / Salidas / Responsabilidades | Dependencias críticas |
| :--- | :--- | :--- | :--- |
| [build-fedora-port.sh](../../build-fedora-port.sh) | Ensamblador maestro del árbol local `dist/` | Lee los paquetes provistos por el usuario `com.huawei.ideashare_7.06.1.83_amd64.deb` (`$1`) y `uos_x86_64.deb` (`$2`); preserva `files/config/` intacto; aísla `key/` con `key/config/`; ajusta `<cacheSize>` en `key/config/log_config.xml` a `1048576`/`524288`; compila shims e `IdeaShareKey`; parchea ELFs, `.rodata` y `CaptureThreadFunc` (30 FPS en `0x1a271c` y `0xbf21d`) | `ar`, `tar`, `gcc`, `python3`, `patch_elf_fedora.py` |
| [build-rpm.sh](../../build-rpm.sh) | Generador local de paquete `.rpm` nativo | Ejecuta `build-fedora-port.sh` y empaqueta `dist/` con `rpmbuild` sobre `packaging/com.huawei.ideashare.spec` generando RPMs en `rpms/x86_64/` (ignorado por Git) | `rpmbuild` |
| [install-fedora.sh](../../install-fedora.sh) | Instalador directo en sistema Fedora (`root`) | Verifica librerías nativas en `/usr/lib64`, instala `dist/` en `/opt/apps` y `/usr`, aplica `setcap -r` en `IdeaShare` y `cap_dac_override+ep` en `IdeaShareRvrsCtl`, recarga `udev` y `firewalld` | `sudo`, `setcap`, `udevadm`, `firewall-cmd` |
| [uninstall-fedora.sh](../../uninstall-fedora.sh) | Desinstalador limpio | Detiene procesos, elimina `/opt/apps/com.huawei.ideashare`, symlinks `/usr/bin/ideashare*`, `.desktop`, icono, regla `udev` y servicio `firewalld` | `sudo` |

---

## Código Fuente Nativo en C y Mapas de Símbolos (`src/`)

| Archivo | Propósito exacto | Entradas / Salidas / Responsabilidades | Dependencias críticas |
| :--- | :--- | :--- | :--- |
| [src/wayland_capture_bridge.c](../../src/wayland_capture_bridge.c) | Puente **Wayland + Portal + PipeWire**, ajuste UDP y telemetría (`libpwcap.so.0`) | Intercepta `XGetImage`, `XShmGetImage`, `XShmDetach`, `XCloseDisplay` y `setsockopt` (`SO_SNDBUF >= 524288` para `SOCK_DGRAM`); double-buffering `g_frame_buf[2]` + LUT; `O_CLOEXEC`/`FD_CLOEXEC`; métricas JSONL (`pw_fps`, `xshm_fps`, `xshm_dt_avg_us`, `xshm_jitter_max_us` EMA, `udp2222_sendq`, `net_iface`, `net_tx_drops`) en `~/.log/com.huawei.ideashare/telemetry.log` | `libdbus-1.so.3`, `libpipewire-0.3.so.0`, `libX11.so.6`, `libXext.so.6`, `xdg-desktop-portal` |
| [src/stdcxx_once_compat.c](../../src/stdcxx_once_compat.c) | Compatibilidad ABI GCC 10 non-TLS para `std::call_once` | Provee `_ZSt14__once_functor`, `_ZSt16__get_once_mutexv`, `_ZSt27__set_once_functor_lock_ptr...` usados por `libidea_video_{master,vlink}.so` | `libpwcap.map` (`GLIBCXX_3.4.11/12`), `__once_proxy` de Fedora |
| [src/libpwcap.map](../../src/libpwcap.map) | Script de versiones ELF de `libpwcap.so.0` | Exporta `PWCAP_1.0`, `GLIBCXX_3.4.11`/`3.4.12` y `setsockopt` (`GLIBC_2.2.5`), ocultando símbolos internos | Enlazador GNU `ld` |
| [src/pulsecommon_shim.c](../../src/pulsecommon_shim.c) | Shim `libpulsecommon-2.34.so` sobre **PipeWire-PulseAudio** (`PULSE_0`) | Sanitiza `device.description` en `module-null-sink`/`module-virtual-source` (`IdeaLoop.speaker`); sintetiza `device.form_factor="internal"` en micrófonos ALSA/UCM2; protege `alsa_input.*`/`IdeaUltra` en `pa_simple_new()`; abre log con `"ae"` (`O_CLOEXEC`) | `libpulse.so.0`, `libpulse-simple.so.0`, `pulsecommon.map` |
| [src/pulsecommon.map](../../src/pulsecommon.map) | Script de versiones ELF de `libpulsecommon-2.34.so` | Exporta los 5 hooks PulseAudio bajo versión `PULSE_0` requerida por los `.dynsym` | Enlazador GNU `ld` |
| [src/ideashare_key_app.c](../../src/ideashare_key_app.c) | Binario nativo `IdeaShareKey` para dongle USB HID `12d1:f001` | Sondeo real `/sys/bus/usb/devices/*` (`bInterfaceClass==03`) + R/W `/dev/bus/usb/BBB/DDD`; hilo hotplug cada `500 ms` con notificaciones; `--check-usb` con salida `1` si ausente; `logLevel=1` por defecto; `pipe2(..., O_CLOEXEC)` y cierre de FDs `>=3` antes de `execv`; `sigaction` + `StopPlay()` + `_exit(0)` | `libusb-1.0.so.0`, `libpwcap.so.0`, `libXrandr.so.2`, `pactl`, `99-huawei-ideashare.rules` |

---

## Herramientas de Parcheo y Diagnóstico (`tools/`)

| Archivo | Propósito exacto | Entradas / Salidas / Responsabilidades | Dependencias críticas |
| :--- | :--- | :--- | :--- |
| [tools/patch_elf_fedora.py](../../tools/patch_elf_fedora.py) | Parcheador ELF64 puro en Python | Modifica in-place `PT_INTERP` (`--set-interp`), `DT_RPATH`/`DT_RUNPATH` (`--set-rpath`), `DT_NEEDED` (`--replace-needed`, `--promote-needed`), `.rodata` (`--replace-cstr`) e instrucciones binarias por dirección virtual (`--patch-vaddr VADDR:OLDHEX:NEWHEX`) | Python 3 stdlib |
| [tools/ideashare-diag.sh](../../tools/ideashare-diag.sh) | Diagnóstico de entorno, GPU/VA-API/NVENC, ultrasonido, VLAN y UDP `2222` (`ideashare-diag`) | Inspecciona sesión Wayland/portal, readiness GPU (`vainfo`, `libnvidia-encode.so.1`, nota `H264SwEncoder`), micrófono 18–22 kHz y filtros DSP (`rnnoise`/`easyeffects`/`echo-cancel`), NICs físicas vs virtuales/VPN (`tailscale0`, `vmnet*`), topología VLAN vs ultrasonido, `ss -unpi` UDP `2222`, `iw power_save`, USB `12d1:f001`, telemetría y `firewalld` (`--fix-firewall`) | `iproute`, `pciutils`, `pipewire-utils`, `libva-utils`, `firewalld`, `systemd` |

---

## Empaquetado, Launchers y Reglas del Sistema (`packaging/`)

| Archivo | Propósito exacto | Entradas / Salidas / Responsabilidades | Dependencias críticas |
| :--- | :--- | :--- | :--- |
| [packaging/com.huawei.ideashare.spec](../../packaging/com.huawei.ideashare.spec) | Spec RPM oficial (`Release: 6.fedora%{?dist}`) | Declara dependencias nativas Fedora (`Requires`, incl. `libva-utils`), empaqueta `dist/` local y configura capabilities, `udev` y `firewalld` en `%post` | `rpmbuild`, `dnf` |
| [packaging/ideashare.sh](../../packaging/ideashare.sh) | Launcher CLI `/usr/bin/ideashare` | Auto-detecta Wayland (`IDEASHARE_WAYLAND_CAPTURE=1`), preserva `DISPLAY` XWayland, inicia `reverse_detect.sh` en X11 y lanza Qt con `QT_QPA_PLATFORM=xcb` | `files/bin/IdeaShare` |
| [packaging/ideashare-key.sh](../../packaging/ideashare-key.sh) | Launcher CLI `/usr/bin/ideashare-key` | Auto-detecta Wayland, configura `LD_LIBRARY_PATH=${KEY_DIR}/lib` y `QT_PLUGIN_PATH`, ejecuta `key/bin/IdeaShareKey` | `key/bin/IdeaShareKey` |
| [packaging/reverse_detect.sh](../../packaging/reverse_detect.sh) | Demonio auxiliar `/tmp/.ideashare_socket` | Crea el socket Unix de eventos de control inverso en sesiones X11 | `IdeaShareRvrsCtl` |
| [packaging/99-huawei-ideashare.rules](../../packaging/99-huawei-ideashare.rules) | Reglas `udev` USB/HID/uinput | Otorga permisos `0666`/`uaccess` sin root al dongle USB HID `12d1:f001`, `hidraw` y `/dev/uinput` | `systemd-udevd` |
| [packaging/ideashare-firewalld.xml](../../packaging/ideashare-firewalld.xml) | Definición de servicio `firewalld` (`ideashare`) | Abre puertos `4999/tcp`, `1444/tcp`, `13333/udp`, `51003/udp`, `5353/udp` y protocolo `igmp` | `firewalld` |
| [packaging/com.huawei.ideashare.desktop](../../packaging/com.huawei.ideashare.desktop) | Plantilla `.desktop` GNOME/KDE para IdeaShare | Lanza `/opt/apps/com.huawei.ideashare/files/bin/ideashare.sh` | `desktop-file-utils` |
| [packaging/com.huawei.ideashare-key.desktop](../../packaging/com.huawei.ideashare-key.desktop) | Plantilla `.desktop` GNOME/KDE para IdeaShare Key | Lanza `/opt/apps/com.huawei.ideashare/key/bin/ideashare-key.sh` en terminal | `desktop-file-utils` |

---

## Estructura Instalada en Fedora (`/opt/apps/com.huawei.ideashare/` y `/usr/`)
*(Generada localmente en el equipo del usuario a partir de sus archivos `.deb` oficiales; nunca almacenada en Git.)*

- `/opt/apps/com.huawei.ideashare/files/` — Cliente principal **v7.06.1.83** (`files/config/` preservado intacto para verificación de firma).
- `/opt/apps/com.huawei.ideashare/key/` — Runtime aislado **v7.06.1.03** para **IdeaShare Key** (`key/bin/IdeaShareKey`, `key/lib/`, `key/config/` con `log_config.xml` ajustado a `1048576`/`524288`).
- `/usr/bin/{ideashare,ideashare-key,ideashare-diag}`, `/usr/lib/firewalld/services/ideashare.xml` y `/etc/udev/rules.d/99-huawei-ideashare.rules`.
