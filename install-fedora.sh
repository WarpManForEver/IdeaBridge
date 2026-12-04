#!/bin/bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
DIST_DIR="${ROOT_DIR}/dist"

if [ "${EUID}" -ne 0 ]; then
    echo "Please run as root: sudo $0" >&2
    exit 1
fi

if [ ! -d "${DIST_DIR}/opt/apps/com.huawei.ideashare" ]; then
    echo "Staging directory not found. Running build-fedora-port.sh first..."
    bash "${ROOT_DIR}/build-fedora-port.sh"
fi

echo "=== Checking Fedora runtime dependencies ==="
REQUIRED_LIBS=(
    "/usr/lib64/libpipewire-0.3.so.0"
    "/usr/lib64/libdbus-1.so.3"
    "/usr/lib64/libpulse.so.0"
    "/usr/lib64/libpulse-simple.so.0"
    "/usr/lib64/libusb-1.0.so.0"
    "/usr/lib64/libX11.so.6"
    "/usr/lib64/libXext.so.6"
    "/usr/lib64/libXdmcp.so.6"
    "/usr/lib64/libXrandr.so.2"
    "/usr/lib64/libXfixes.so.3"
    "/usr/lib64/libXinerama.so.1"
    "/usr/lib64/libxcb.so.1"
    "/usr/lib64/libxkbcommon-x11.so.0"
    "/usr/lib64/libsqlite3.so.0"
    "/usr/lib64/libcjson.so.1"
    "/usr/lib64/libsndfile.so.1"
)

MISSING=0
for lib in "${REQUIRED_LIBS[@]}"; do
    if [ ! -e "$lib" ]; then
        echo "  MISSING: $lib" >&2
        MISSING=1
    fi
done

if [ "$MISSING" -ne 0 ]; then
    echo "" >&2
    echo "Install missing Fedora dependencies with:" >&2
    echo "  sudo dnf install pipewire-libs pipewire-pulseaudio pulseaudio-libs xdg-desktop-portal \\" >&2
    echo "       libusb1 libX11 libXext libXdmcp libXrandr libXfixes libXinerama libxcb \\" >&2
    echo "       libxkbcommon-x11 sqlite-libs cjson libsndfile dbus-libs desktop-file-utils libcap" >&2
    exit 1
fi

echo "=== Stopping any running IdeaShare instances ==="
pkill -TERM -x IdeaShare 2>/dev/null || true
pkill -TERM -x IdeaShareKey 2>/dev/null || true
pkill -TERM -x IdeaShareRvrsCtl 2>/dev/null || true

echo "=== Installing files into /opt/apps/com.huawei.ideashare and /usr ==="
rm -rf /opt/apps/com.huawei.ideashare
mkdir -p /opt/apps /usr/bin /usr/share/applications /usr/share/icons/hicolor/scalable/apps /etc/udev/rules.d /usr/lib/firewalld/services

cp -a "${DIST_DIR}/opt/apps/com.huawei.ideashare" /opt/apps/com.huawei.ideashare
cp -a "${DIST_DIR}/usr/bin/ideashare" /usr/bin/ideashare
cp -a "${DIST_DIR}/usr/bin/ideashare-diag" /usr/bin/ideashare-diag
cp -a "${DIST_DIR}/usr/bin/ideashare-key" /usr/bin/ideashare-key
cp -a "${DIST_DIR}/usr/share/applications/com.huawei.ideashare.desktop" /usr/share/applications/
cp -a "${DIST_DIR}/usr/share/applications/com.huawei.ideashare-key.desktop" /usr/share/applications/
cp -a "${DIST_DIR}/usr/share/icons/hicolor/scalable/apps/com.huawei.ideashare.svg" /usr/share/icons/hicolor/scalable/apps/
install -m 0644 "${DIST_DIR}/etc/udev/rules.d/99-huawei-ideashare.rules" /etc/udev/rules.d/99-huawei-ideashare.rules
install -m 0644 "${DIST_DIR}/usr/lib/firewalld/services/ideashare.xml" /usr/lib/firewalld/services/ideashare.xml

echo "=== Configuring Linux capabilities (/dev/uinput reverse control; keep IdeaShare dumpable for xdg-desktop-portal) ==="
if command -v setcap >/dev/null 2>&1; then
    setcap -r /opt/apps/com.huawei.ideashare/files/bin/IdeaShare 2>/dev/null || true
    setcap cap_dac_override+ep /opt/apps/com.huawei.ideashare/files/bin/IdeaShareRvrsCtl || true
fi
rm -rf /tmp/.ideashare_socket*

echo "=== Reloading udev rules for IdeaShare Key (12d1:f001) and /dev/uinput ==="
if command -v udevadm >/dev/null 2>&1; then
    udevadm control --reload-rules || true
    udevadm trigger --subsystem-match=usb --attr-match=idVendor=12d1 --attr-match=idProduct=f001 || true
    udevadm trigger --subsystem-match=hidraw || true
    udevadm trigger --name-match=uinput || true
fi

echo "=== Configuring firewalld service (4999/tcp, 1444/tcp, 13333/udp, 51003/udp, 5353/udp, igmp) ==="
if command -v firewall-cmd >/dev/null 2>&1 && systemctl is-active --quiet firewalld 2>/dev/null; then
    firewall-cmd --reload >/dev/null 2>&1 || true
    ZONE="$(firewall-cmd --get-default-zone 2>/dev/null || echo public)"
    firewall-cmd --permanent --zone="${ZONE}" --add-service=ideashare >/dev/null 2>&1 || true
    firewall-cmd --permanent --zone="${ZONE}" --add-service=mdns >/dev/null 2>&1 || true
    firewall-cmd --reload >/dev/null 2>&1 || true
fi

echo "=== Updating desktop and icon caches ==="
command -v update-desktop-database >/dev/null 2>&1 && update-desktop-database -q /usr/share/applications || true
command -v gtk-update-icon-cache >/dev/null 2>&1 && gtk-update-icon-cache -q -f /usr/share/icons/hicolor || true

echo ""
echo "=== Huawei IdeaShare installed successfully on Fedora! ==="
echo "  Projection Code GUI:  ideashare        (or 'IdeaShare' in Application Menu)"
echo "  IdeaShare Key (USB):  ideashare-key    (or 'IdeaShare Key' in Application Menu)"
echo "  Diagnostics / FW:     ideashare-diag   (or 'sudo ideashare-diag --fix-firewall')"
