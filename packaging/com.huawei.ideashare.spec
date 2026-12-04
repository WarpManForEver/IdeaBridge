%global debug_package %{nil}
%global __brp_check_rpaths %{nil}
%global __brp_strip %{nil}
%global __brp_strip_comment_note %{nil}
%global __brp_strip_static_archive %{nil}
%global _build_id_links none

AutoReqProv: no

Name:           com.huawei.ideashare
Version:        7.06.1.83
Release:        6.fedora%{?dist}
Summary:        Huawei IdeaShare & IdeaShare Key wireless projection client for Fedora Linux
License:        Proprietary
URL:            https://www.huaweicloud.com/intl/en-us/product/ideashare.html
ExclusiveArch:  x86_64

Requires:       glibc >= 2.34
Requires:       libstdc++
Requires:       libgcc
Requires:       libgomp
Requires:       pipewire-libs
Requires:       pipewire-pulseaudio
Requires:       pulseaudio-libs
Requires:       xdg-desktop-portal
Requires:       dbus-libs
Requires:       libusb1
Requires:       libX11
Requires:       libXext
Requires:       libXdmcp
Requires:       libXfixes
Requires:       libXinerama
Requires:       libXrandr
Requires:       libXrender
Requires:       libxcb
Requires:       xcb-util-wm
Requires:       xcb-util-image
Requires:       xcb-util-keysyms
Requires:       xcb-util-renderutil
Requires:       xcb-util
Requires:       libxkbcommon
Requires:       libxkbcommon-x11
Requires:       fontconfig
Requires:       freetype
Requires:       expat
Requires:       zlib-ng-compat
Requires:       sqlite-libs
Requires:       cjson
Requires:       libsndfile
Requires:       desktop-file-utils
Requires:       libcap
Requires:       iproute
Requires:       pciutils

%description
Huawei IdeaShare adapted natively for Fedora Linux (Wayland + PipeWire & X11):
- Projection Code client (v7.06.1.83) for 6/8/14-digit projection codes, LAN
  discovery, audio sharing via PipeWire-PulseAudio, and reverse touch control.
- IdeaShare Key companion (v7.06.1.03 SDK) for Huawei IdeaShare Key USB
  transmitter dongles (12d1:f001) over libusb-1.0 with udev non-root access.
- Native Fedora Wayland + xdg-desktop-portal ScreenCast + PipeWire capture
  bridge (libpwcap.so.0) enabling full Wayland desktop projection on GNOME/KDE.

%install
rm -rf %{buildroot}
cp -a %{_sourcedir}/dist/. %{buildroot}/

%post
if command -v setcap >/dev/null 2>&1; then
    setcap -r /opt/apps/com.huawei.ideashare/files/bin/IdeaShare 2>/dev/null || true
    setcap cap_dac_override+ep /opt/apps/com.huawei.ideashare/files/bin/IdeaShareRvrsCtl || true
fi
rm -rf /tmp/.ideashare_socket*
if command -v udevadm >/dev/null 2>&1; then
    udevadm control --reload-rules || true
    udevadm trigger --subsystem-match=usb --attr-match=idVendor=12d1 --attr-match=idProduct=f001 || true
fi
if command -v firewall-cmd >/dev/null 2>&1 && systemctl is-active --quiet firewalld 2>/dev/null; then
    firewall-cmd --reload >/dev/null 2>&1 || true
    ZONE="$(firewall-cmd --get-default-zone 2>/dev/null || echo public)"
    firewall-cmd --permanent --zone="${ZONE}" --add-service=ideashare >/dev/null 2>&1 || true
    firewall-cmd --permanent --zone="${ZONE}" --add-service=mdns >/dev/null 2>&1 || true
    firewall-cmd --reload >/dev/null 2>&1 || true
fi
command -v update-desktop-database >/dev/null 2>&1 && update-desktop-database -q /usr/share/applications || true
command -v gtk-update-icon-cache >/dev/null 2>&1 && gtk-update-icon-cache -q -f /usr/share/icons/hicolor || true

%preun
if [ "$1" -eq 0 ]; then
    pkill -TERM -x IdeaShare 2>/dev/null || true
    pkill -TERM -x IdeaShareKey 2>/dev/null || true
    pkill -TERM -x IdeaShareRvrsCtl 2>/dev/null || true
fi

%postun
if [ "$1" -eq 0 ]; then
    command -v udevadm >/dev/null 2>&1 && udevadm control --reload-rules || true
    if command -v firewall-cmd >/dev/null 2>&1 && systemctl is-active --quiet firewalld 2>/dev/null; then
    firewall-cmd --reload >/dev/null 2>&1 || true
    ZONE="$(firewall-cmd --get-default-zone 2>/dev/null || echo public)"
    firewall-cmd --permanent --zone="${ZONE}" --add-service=ideashare >/dev/null 2>&1 || true
    firewall-cmd --permanent --zone="${ZONE}" --add-service=mdns >/dev/null 2>&1 || true
    firewall-cmd --reload >/dev/null 2>&1 || true
fi
command -v update-desktop-database >/dev/null 2>&1 && update-desktop-database -q /usr/share/applications || true
fi

%files
/opt/apps/com.huawei.ideashare
/usr/bin/ideashare
/usr/bin/ideashare-diag
/usr/bin/ideashare-key
/usr/share/applications/com.huawei.ideashare.desktop
/usr/share/applications/com.huawei.ideashare-key.desktop
/usr/share/icons/hicolor/scalable/apps/com.huawei.ideashare.svg
/usr/lib/firewalld/services/ideashare.xml
%config(noreplace) /etc/udev/rules.d/99-huawei-ideashare.rules

%changelog
* Thu Dec 03 2026 IdeaShare Fedora Port <port@fedora> - 7.06.1.83-6.fedora
- Fixed ParseOneLogBaseInfo fail:1 / GetLogCfgFromXml fail by clamping key/config/log_config.xml cacheSize to validated [131072..1048576] bounds (1048576 / 524288)
- Replaced stale USB Key check with zero-false-positive sysfs + HID (03) + /dev/bus/usb access probe and added real-time 500ms USB hotplug monitoring thread in IdeaShareKey
- Unlocked 30.0 FPS capture in X11ScreenCapturer::CaptureThreadFunc() (bypassing Huawei Kirin-only 50ms/20fps branch in files/ and key/ libidea_video_vlink.so)
- Fixed real EMA frame jitter measurement, added UDP 2222 Send-Q + active physical NIC tx_dropped telemetry to telemetry.log, added O_CLOEXEC across all log/PipeWire/pipe FDs, and added UDP SO_SNDBUF (>=512 KiB) tuning
- Refined pulsecommon_shim.c ultrasonic internal mic detection for PipeWire pa_source_info->proplist and guarded physical/ultrasonic mics from monitor fallback (zero audio bridge regression)
- Extended ideashare-diag with VA-API/NVENC encode readiness, 18-22 kHz ultrasonic mic DSP checks, physical vs virtual/VPN NIC separation, and VLAN/UDP 2222 diagnostics

* Thu Dec 03 2026 IdeaShare Fedora Port <port@fedora> - 7.06.1.83-5.fedora
- Fixed IdeaShare Key plog_custom.c >80% cache saturation (default SDK logLevel=1 ERROR-only + 4x cacheSize in key/config/log_config.xml) and eliminated glibc "corrupted double-linked list" crash on SIGINT/Ctrl+C (sigaction + StopPlay + PipeWire sink restore + clean _exit)
- Upgraded libpwcap.so.0 with lock-minimal double-buffering, direct BGRA memcpy path, zero-division cached X-scaling LUT, configurable IDEASHARE_PWCAP_FPS, and structured JSONL telemetry (~/.log/com.huawei.ideashare/telemetry.log)
- Upgraded libpulsecommon-2.34.so (PULSE_0 symbol versioning, PipeWire module-null-sink/virtual-source property quoting, pa_proplist_gets device.form_factor="internal" synthesis for ultrasonic discovery, pa_simple_new monitor fallback) + PipeWire audio routing in IdeaShareKey
- Added firewalld service definition (/usr/lib/firewalld/services/ideashare.xml) and ideashare-diag environment/network/telemetry diagnostic utility

* Thu Dec 03 2026 IdeaShare Fedora Port <port@fedora> - 7.06.1.83-4.fedora
- Isolated UOS v7.06.1.03 config/ XMLs into /opt/apps/com.huawei.ideashare/key/config/ and patched key/lib config path strings (libidea_om_cust_util.so, libidea_om_log_server.so, libidea_audio_engine.so)
- Fixes IdeaShare Key black screen and 5-second disconnect (error 301) caused by v7.06.1.03 VIDEOINIT/audio loading incompatible v7.06.1.83 XML configs (terminal 200 vs 15, chip IdeaShare vs HI3751V900, CASTIN port 97 vs 82, memory queue needInit=0 vs 1)
- Linked libXrandr.so.2 into IdeaShareKey and improved IdeaShare Key callback diagnostics

* Wed Dec 02 2026 IdeaShare Fedora Port <port@fedora> - 7.06.1.83-3.fedora
- Fixed parse_video_format_pod() to unwrap SPA_TYPE_Choice (Mutter 51 wraps SPA_FORMAT_VIDEO_size in Choice) + chunk-stride dimension fallback
- Moved xdg-desktop-portal ScreenCast startup to an async background thread so CaptureThreadFunc() never builds a catch-up burst (fixes false "Insufficient computer performance" warning)
- Vectorized BGRA/BGRx frame copy and rate-limited error logging

* Wed Dec 02 2026 IdeaShare Fedora Port <port@fedora> - 7.06.1.83-2.fedora
- Removed cap_net_raw+ep on IdeaShare binary so xdg-desktop-portal can inspect /proc/<pid>/root on Wayland
- Added PR_SET_DUMPABLE=1 defense-in-depth and fixed D-Bus Response signal wait (dbus_connection_read_write)
- Fixed XGetImage Wayland synthesis, CapturePicture thumbnail guard, and SPA_PARAM_Buffers MemPtr|MemFd negotiation for NVIDIA/Mutter

* Wed Dec 02 2026 IdeaShare Fedora Port <port@fedora> - 7.06.1.83-1.fedora
- Full Fedora Linux port combining IdeaShare 7.06.1.83 (Projection Code) and IdeaShare Key SDK (7.06.1.03)
- Unbundled glibc 2.34 & system libs to link natively against Fedora glibc, PipeWire-PulseAudio, libusb1, X11/XCB
- Added libpwcap.so.0 native Wayland/xdg-desktop-portal/PipeWire ScreenCast capture bridge
- Added IdeaShareKey native companion executable and 12d1:f001 udev rules
