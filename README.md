# IdeaLinux

> 🌐 **Idioma:** [English](docs/en/README.md) | **Español** · 📖 [Arquitectura Técnica](./ARCHITECTURE.md) · 🗺️ [Mapa de Archivos](./FILE_MAP.md) · 📄 [Licencia (MIT)](../../LICENSE)

![Cliente IdeaLinux ejecutándose de forma nativa en Fedora GNOME Wayland](../../assets/Image2.png)

![Lanzadores de IdeaShare e IdeaShare Key en Fedora GNOME](../../assets/Image1.png)

> [!WARNING]
> Este proyecto ha sido creado con el apoyo de herramientas de Inteligencia Artificial Generativa, ya que fue construido para no depender de otros sistemas operativos como Windows. Puedes utilizarlo para tu uso personal; sin embargo, no me hago responsable de los daños causados ni de otras responsabilidades derivadas de su uso.
>
> Si deseas hacer un *Pull Request* para mejorar el proyecto, adelante, no hay ningun problema; sin embargo, ten en cuenta que los cambios propuestos seran probados con proyectores/pantallas reales y pueden demorar un tiempo en ser aceptados, ya que actualmente solo puedo realizar pruebas en la universidad.

---

**IdeaLinux** es una capa de compatibilidad comunitaria independiente y cadena de empaquetado para **Fedora Linux (`x86_64`)** que permite ejecutar de forma nativa los clientes oficiales **Huawei IdeaShare** (`v7.06.1.83`) y **Huawei IdeaShare Key** (`v7.06.1.03`) en escritorios **Wayland + PipeWire**, sesiones **X11** y portátiles con GPU híbrida **AMD + NVIDIA**.

> **Aviso importante:** Este repositorio contiene **únicamente shims de compatibilidad originales, herramientas de parcheo ELF, definiciones de empaquetado y documentación**. No incluye ni redistribuye binarios, librerías, iconos, archivos XML internos del SDK ni instaladores `.deb` propietarios de Huawei.

---

## Características Verificadas en el Código Real

- **Puente Nativo de Captura Wayland y X11 (`libpwcap.so.0`)**
  - Interpone llamadas X11 de captura raíz (`XGetImage`, `XShmGetImage`, `XShmDetach`, `XCloseDisplay`) y las conecta con `org.freedesktop.portal.ScreenCast` + PipeWire (`SPA_DATA_MemPtr | SPA_DATA_MemFd`) en GPUs híbridas.
  - Double-buffering sin contención (`g_frame_buf[2]`), escalado rápido por tabla LUT horizontal, descriptores con `O_CLOEXEC`/`FD_CLOEXEC` (evita fugas de FDs hacia `vmstat`) e inicialización D-Bus asíncrona.
  - **Desbloqueo de 30.0 FPS:** Parchea `X11ScreenCapturer::CaptureThreadFunc` localmente en `libidea_video_vlink.so` para eliminar el tope de 20.0 FPS (`50 ms`) fuera de CPUs Kirin en `x86_64`.
- **Optimización de Red y Cola UDP `2222`**
  - Interpone `setsockopt` (`GLIBC_2.2.5`) para elevar `SO_SNDBUF` en sockets RTP `SOCK_DGRAM` a un mínimo de `524288` bytes (`IDEASHARE_UDP_SNDBUF`).
  - La telemetría monitoriza pérdidas TX en la NIC física activa (`net_iface`, `net_tx_drops`) ignorando interfaces virtuales/VPN (`tailscale*`, `vmnet*`, `docker*`, `virbr*`, `veth*`, `br-*`).
- **Puente PipeWire-PulseAudio y Descubrimiento Ultrasónico (`libpulsecommon-2.34.so`)**
  - Exporta símbolos versionados `PULSE_0` promovidos a `DT_NEEDED[0]`.
  - Mantiene intacto el espejo de audio virtual (`IdeaLoop.speaker` e `IdeaLoop.speaker.monitor` vía `pa_simple_new`) saneando `device.description` para `pipewire-pulse`.
  - Sintetiza `device.form_factor="internal"` en `pa_proplist_gets()` para micrófonos integrados ALSA/WirePlumber UCM2 (habilitando la detección ultrasónica de 18–22 kHz) y protege fuentes físicas `alsa_input.*` frente a desvíos al monitor.
- **Dongle USB Huawei IdeaShare Key `12d1:f001` (`IdeaShareKey`)**
  - Aísla la configuración `v7.06.1.03` (`key/config/`) respecto a `v7.06.1.83` (`files/config/`).
  - Sondea `/sys/bus/usb/devices/*` (`bInterfaceClass == 03`) y acceso R/W a `/dev/bus/usb` (`--check-usb`), ejecuta hilo hotplug USB cada `500 ms` con notificaciones de escritorio, ajusta buffers de `log_config.xml` en el rango validado (`1048576` / `524288`) y realiza apagado limpio con `sigaction` + `StopPlay()` + `_exit(0)`.
- **Compatibilidad GPU Híbrida (AMD Radeon + NVIDIA GeForce)**
  - Verificado en **AMD Radeon 680M (iGPU)** + **NVIDIA GeForce RTX 4050 Mobile (dGPU)** bajo Fedora 45 GNOME Wayland.
  - Nota técnica transparente: El códec propietario Linux (`libidea_video_h264se.so` / `H264SwEncoder`) codifica H.264 únicamente por CPU (el binario de Huawei no trae backend VA-API/NVENC). `ideashare-diag` comprueba además la disponibilidad en el sistema de VA-API (`vainfo`) y NVIDIA NVENC (`libnvidia-encode.so.1`).
- **Diagnóstico y Telemetría (`ideashare-diag`)**
  - Inspección integral de sesión gráfica, GPU, micrófono 18–22 kHz y filtros DSP PipeWire, VLAN/NICs virtuales, puerto UDP `2222`, USB `12d1:f001`, `firewalld` (`--fix-firewall`) y telemetría JSONL (`~/.log/com.huawei.ideashare/telemetry.log`).

---

## Requisitos Previos (Paquetes Oficiales Aportados por el Usuario)

1. **Fedora Linux (`x86_64`)** con Wayland (`xdg-desktop-portal` + PipeWire) o X11.
2. **Paquetes oficiales descargados directamente por el usuario desde el sitio web oficial de Huawei:**
   - `com.huawei.ideashare_7.06.1.83_amd64.deb` (Cliente oficial IdeaShare Linux)
   - `uos_x86_64.deb` (Paquete oficial con el SDK `7.06.1.03`, necesario si usas la llave USB Key)
   > Estos instaladores propietarios **no** se redistribuyen en este repositorio. Guárdalos en una ubicación local fuera del repo o en una carpeta ignorada por `.gitignore` (`../` o `vendor/`).
3. **Dependencias de compilación y ejecución en Fedora:**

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

## Estructura del Proyecto

Consulta [FILE_MAP.md](./FILE_MAP.md) para el inventario detallado de archivos y [ARCHITECTURE.md](./ARCHITECTURE.md) para la arquitectura interna de runtime y ABI. Rutas principales desde la raíz:
- Raíz del repositorio: [`README.md`](../../README.md), [`LICENSE`](../../LICENSE), [`.gitignore`](../../.gitignore), [`build-fedora-port.sh`](../../build-fedora-port.sh), [`build-rpm.sh`](../../build-rpm.sh), [`install-fedora.sh`](../../install-fedora.sh), [`uninstall-fedora.sh`](../../uninstall-fedora.sh).
- Portadas: [`assets/`](../../assets/Image2.png) (`Image2.png`, `Image1.png`).
- Código fuente y scripts: [`src/`](../../src/wayland_capture_bridge.c), [`tools/`](../../tools/patch_elf_fedora.py), [`packaging/`](../../packaging/com.huawei.ideashare.spec).
- Documentación bilingüe: [`docs/en/`](../en/README.md) y [`docs/es/`](./README.md).

---

## Instalación, Permisos y Ejecución

### 1. Compilar Localmente desde tus Paquetes `.deb` Oficiales
```bash
# Opción A: Compilar e instalar RPM nativo localmente (busca los .deb en la carpeta superior ../)
./build-rpm.sh
sudo dnf upgrade --refresh ./rpms/x86_64/com.huawei.ideashare-7.06.1.83-*.rpm

# Opción B: Construir indicando rutas externas a los .deb e instalar directamente
./build-fedora-port.sh /ruta/a/com.huawei.ideashare_7.06.1.83_amd64.deb /ruta/a/uos_x86_64.deb
sudo ./install-fedora.sh
```

### 2. Reglas `udev`, `firewalld` y Códecs Opcionales
- **Permisos USB (`udev`):** Registra `/etc/udev/rules.d/99-huawei-ideashare.rules` con permisos `uaccess` + `0666` para `12d1:f001` y `uinput`. Desconecta y vuelve a conectar el dongle tras instalar.
- **Firewall (`firewalld`):** Habilita `4999/tcp`, `1444/tcp`, `13333/udp`, `51003/udp`, `5353/udp` e `igmp`. Puedes aplicarlo con `sudo ideashare-diag --fix-firewall`.
- **Códecs VA-API / NVENC (Opcional):** Para habilitar aceleración hardware en otras apps Fedora, puedes instalar `mesa-va-drivers-freeworld` / `nvidia-vaapi-driver` desde RPM Fusion.

### 3. Ejecución
```bash
ideashare                    # Cliente gráfico por Código de Proyección, LAN y Ultrasonido
ideashare-key                # Dongle USB IdeaShare Key (modo interactivo)
ideashare-key --check-usb    # Verifica presencia física 12d1:f001 y permisos HID (0=OK, 1=ausente/sin permisos)
ideashare-key --daemon       # Modo en segundo plano
ideashare-diag               # Diagnóstico integral del sistema, GPU, audio y red
```

---

## Telemetría y Solución de Problemas

- **Telemetría de rendimiento:** Al proyectar bajo Wayland, `libpwcap.so.0` guarda métricas JSONL en `~/.log/com.huawei.ideashare/telemetry.log`. Variables principales: `IDEASHARE_PWCAP_FPS=30`, `IDEASHARE_UDP_SNDBUF=524288`, `IDEASHARE_TELEMETRY=1`, `IDEASHARE_TELEMETRY_INTERVAL_SEC=5`, `IDEASHARE_ULTRASOUND_MIC_FIX=1`, `IDEASHARE_KEY_LOG_LEVEL=1`, `IDEASHARE_WAYLAND_CAPTURE=0`.
- **Descubrimiento local vs. entre VLANs:** El cliente Linux de Huawei no implementa BLE/BlueZ. En la misma VLAN L2 operan mDNS (`5353/udp`) y broadcast UDP (`13333/udp`); entre VLANs distintas enrutadas en L3 sin reflector mDNS, **únicamente el descubrimiento ultrasónico (18–22 kHz)** detecta pantallas automáticamente (verifica en `ideashare-diag` sección `[3]` que tu micrófono opere a `>= 48000 Hz` sin filtros DSP, o introduce el código manual de la sala).
- **Pantalla negra en Wayland / ScreenCast:** Comprueba que `xdg-desktop-portal` y tu backend (`xdg-desktop-portal-gnome` o `xdg-desktop-portal-kde`) estén activos y que `/opt/apps/com.huawei.ideashare/files/bin/IdeaShare` no tenga capabilities (`setcap -r`).

---

## Licencia

Todo el código fuente original, shims, scripts, archivos de empaquetado y documentación de este repositorio se distribuyen bajo la **Licencia MIT** — consulta [LICENSE](../../LICENSE).

---

## Aviso Legal y Uso Nominativo de Marcas

**IdeaLinux** es un proyecto comunitario independiente desarrollado exclusivamente con fines de interoperabilidad en Fedora Linux. **No está afiliado, respaldado, patrocinado ni soportado oficialmente por Huawei Technologies Co., Ltd.** Toda mención a marcas y nombres de productos ("Huawei", "IdeaShare", "IdeaHub", "IdeaShare Key") es estrictamente nominativa para identificar compatibilidad técnica. Ningún software propietario, binario, librería ni recurso gráfico de Huawei forma parte ni se redistribuye en este repositorio; el usuario debe obtener el software oficial directamente a través de los canales oficiales de Huawei.
