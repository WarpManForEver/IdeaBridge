#!/bin/bash
set -euo pipefail

if [ "${EUID}" -ne 0 ]; then
    echo "Please run as root: sudo $0" >&2
    exit 1
fi

pkill -TERM -x IdeaShare 2>/dev/null || true
pkill -TERM -x IdeaShareKey 2>/dev/null || true
pkill -TERM -x IdeaShareRvrsCtl 2>/dev/null || true

rm -rf /opt/apps/com.huawei.ideashare
rm -f /usr/bin/ideashare /usr/bin/ideashare-diag /usr/bin/ideashare-key
rm -f /usr/share/applications/com.huawei.ideashare.desktop
rm -f /usr/share/applications/com.huawei.ideashare-key.desktop
rm -f /usr/share/icons/hicolor/scalable/apps/com.huawei.ideashare.svg
rm -f /etc/udev/rules.d/99-huawei-ideashare.rules
rm -f /usr/lib/firewalld/services/ideashare.xml
rm -rf /tmp/.ideashare_socket*

if command -v firewall-cmd >/dev/null 2>&1 && systemctl is-active --quiet firewalld 2>/dev/null; then
    firewall-cmd --reload >/dev/null 2>&1 || true
fi

command -v udevadm >/dev/null 2>&1 && udevadm control --reload-rules || true
command -v update-desktop-database >/dev/null 2>&1 && update-desktop-database -q /usr/share/applications || true

echo "Huawei IdeaShare has been uninstalled."
