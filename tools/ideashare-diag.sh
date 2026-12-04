#!/bin/bash
set -u

LOG_DIR="${HOME}/.log/com.huawei.ideashare"
TEL_LOG="${LOG_DIR}/telemetry.log"
PWCAP_LOG="${LOG_DIR}/wayland_capture.log"
AUDIO_LOG="${LOG_DIR}/audio_bridge.log"
FW_XML_SRC="/usr/lib/firewalld/services/ideashare.xml"

print_help() {
    cat <<EOF
Huawei IdeaShare Diagnostics & Telemetry Helper (Fedora)

Usage: $(basename "$0") [options]
  --fix-firewall    Install/enable IdeaShare ports (4999/tcp, 1444/tcp, 13333/udp, 51003/udp, 5353/udp, igmp) in firewalld (requires root/sudo)
  --help            Show this help

Environment tuning knobs:
  IDEASHARE_PWCAP_FPS=30              PipeWire capture cap (15..60)
  IDEASHARE_UDP_SNDBUF=524288         Minimum SO_SNDBUF (bytes) for UDP RTP sockets (0=off)
  IDEASHARE_TELEMETRY=1               Write JSONL metrics to ${TEL_LOG} (0=off)
  IDEASHARE_TELEMETRY_INTERVAL_SEC=5  Telemetry flush period in seconds
  IDEASHARE_KEY_LOG_LEVEL=1           IdeaShare Key SDK log level (0..4, default 1=ERROR)
  IDEASHARE_ULTRASOUND_MIC_FIX=1      Synthesize device.form_factor=internal on PipeWire internal mics (0=off)
EOF
}

fix_firewall() {
    if [ "${EUID:-$(id -u)}" -ne 0 ]; then
        echo "ERROR: --fix-firewall must be run as root (e.g. sudo ideashare-diag --fix-firewall)" >&2
        exit 1
    fi
    if ! command -v firewall-cmd >/dev/null 2>&1; then
        echo "firewall-cmd not found (firewalld not installed)."
        exit 1
    fi
    if [ ! -f "${FW_XML_SRC}" ]; then
        echo "WARNING: ${FW_XML_SRC} missing; ensure IdeaShare RPM/install-fedora.sh is installed." >&2
    fi
    firewall-cmd --reload || true
    ZONE="$(firewall-cmd --get-default-zone 2>/dev/null || echo public)"
    echo "Applying firewalld service 'ideashare' to zone '${ZONE}'..."
    firewall-cmd --permanent --zone="${ZONE}" --add-service=ideashare
    firewall-cmd --permanent --zone="${ZONE}" --add-service=mdns 2>/dev/null || true
    firewall-cmd --reload
    echo "Active services in '${ZONE}':"
    firewall-cmd --zone="${ZONE}" --list-services
    echo "sysctl rp_filter values:"
    sysctl -a 2>/dev/null | grep -E 'net\.ipv4\.conf\.(all|default|wl|en).*\.rp_filter' || true
}

if [ "${1:-}" = "--help" ] || [ "${1:-}" = "-h" ]; then
    print_help
    exit 0
elif [ "${1:-}" = "--fix-firewall" ]; then
    fix_firewall
    exit 0
fi

echo "=================================================================="
echo " Huawei IdeaShare Fedora Diagnostic & Telemetry Summary"
echo "=================================================================="

echo ""
echo "[1] Graphical Session & Portals"
echo "  XDG_SESSION_TYPE    = ${XDG_SESSION_TYPE:-<unset>}"
echo "  XDG_CURRENT_DESKTOP = ${XDG_CURRENT_DESKTOP:-<unset>}"
echo "  WAYLAND_DISPLAY     = ${WAYLAND_DISPLAY:-<unset>}"
echo "  DISPLAY             = ${DISPLAY:-<unset>}"
rpm -qa 2>/dev/null | grep -E '^xdg-desktop-portal' | sort | sed 's/^/  portal: /' || true

echo ""
echo "[2] GPUs & Hardware Encode Readiness"
lspci -nn 2>/dev/null | grep -iE 'vga|3d|display' | sed 's/^/  /' || true
ls -la /dev/dri/ 2>/dev/null | grep -E 'card|render' | sed 's/^/  /' || true
echo "  Note: Huawei Linux libidea_video_h264se.so uses CPU software H.264 encode (no VA-API/NVENC backend in binary);"
echo "        30 FPS capture pacing & Wayland double-buffering maximize CPU encoder headroom."
if command -v vainfo >/dev/null 2>&1; then
    va_out="$(vainfo 2>&1 || true)"
    echo "$va_out" | grep -E 'Driver version|H264|HEVC|VP9|AV1' | sed 's/^/  vainfo: /' || true
    if ! echo "$va_out" | grep -qE 'VAProfile(H264|HEVC).*VAEntrypointEncSlice'; then
        echo "  VA-API encode: No H.264/HEVC VAEntrypointEncSlice detected (Fedora default Mesa omits patented H.264/HEVC;"
        echo "                 for VA-API encode in other apps on AMD, install mesa-va-drivers-freeworld from RPM Fusion)."
    else
        echo "  VA-API encode: H.264/HEVC hardware encode entrypoints present!"
    fi
fi
if [ -e /usr/lib64/libnvidia-encode.so.1 ]; then
    echo "  NVIDIA NVENC runtime: /usr/lib64/libnvidia-encode.so.1 present"
    command -v nvidia-smi >/dev/null 2>&1 && nvidia-smi --query-gpu=name,driver_version --format=csv,noheader 2>/dev/null | sed 's/^/  nvidia-smi: /' || true
fi

echo ""
echo "[3] PipeWire Audio & Ultrasonic Mic Check (18-22 kHz)"
if command -v pactl >/dev/null 2>&1; then
    pactl info 2>/dev/null | grep -E 'Server Name|Default Sink|Default Source' | sed 's/^/  /' || true
    echo "  Sinks:"
    pactl list short sinks 2>/dev/null | sed 's/^/    /' || true
    echo "  Sources:"
    pactl list short sources 2>/dev/null | sed 's/^/    /' || true
    echo "  Ultrasonic readiness (expects physical non-monitor source at >=44100/48000 Hz without noise-suppression DSP):"
    pactl list sources 2>/dev/null | awk '
        /^Source #/{name=""; spec=""; ff=""; desc=""; in_props=0}
        /^\tName: /{name=$2}
        /^\tDescription: /{sub(/^\tDescription: /,""); desc=$0}
        /^\tSample Specification: /{sub(/^\tSample Specification: /,""); spec=$0}
        /device\.form_factor = /{ff=$0}
        /^$/ {if (name != "" && name !~ /\.monitor$/) printf "    %s | %s | %s | %s\n", name, spec, (ff!=""?ff:"form_factor=<unset (shim->internal)>"), desc}
        END {if (name != "" && name !~ /\.monitor$/) printf "    %s | %s | %s | %s\n", name, spec, (ff!=""?ff:"form_factor=<unset (shim->internal)>"), desc}
    ' || true
    if pactl list short modules 2>/dev/null | grep -qiE 'echo-cancel|rnnoise|easyeffects'; then
        echo "  WARNING: echo-cancel/rnnoise/easyeffects active — these DSP filters can attenuate 18-22 kHz ultrasonic beacons!"
    fi
else
    echo "  pactl not reachable in this environment"
fi

echo ""
echo "[4] Network / VLAN / Virtual Interfaces & UDP 2222"
echo "  Physical vs virtual interfaces:"
ip -brief addr 2>/dev/null | awk '{
    kind = ($1 ~ /^(lo|tailscale|vmnet|docker|virbr|veth|br-)/) ? "virtual/vpn" : "physical/lan";
    printf "    [%s] %s\n", kind, $0
}' || true
ip route show default 2>/dev/null | sed 's/^/  default route: /' || true
echo "  NIC tx/rx error & drop counters (physical interfaces first):"
ip -s link 2>/dev/null | awk '
    /^[0-9]+:/{dev=$2; sub(/:$/, "", dev)}
    /RX:/{getline; rx_err=$3; rx_drop=$4}
    /TX:/{getline; printf "    %-14s rx_err=%s rx_drop=%s tx_err=%s tx_drop=%s\n", dev, rx_err, rx_drop, $3, $4}
' | head -n 16 || true
echo "  VLAN Discovery Note:"
echo "    - Same VLAN/L2 subnet: UDP broadcast/multicast (13333/udp) + mDNS (5353/udp) discover IdeaHub screens."
echo "    - Across different VLANs (e.g. 172.29.68.x <-> 10.29.68.x): L2 broadcast/mDNS cannot cross L3 routers;"
echo "      only Ultrasonic Discovery (18-22 kHz mic, if in room) works automatically (Huawei Linux lacks BLE discovery)."
if command -v iw >/dev/null 2>&1; then
    for w in $(iw dev 2>/dev/null | awk '$1=="Interface"{print $2}'); do
        ps=$(iw dev "$w" get power_save 2>/dev/null || echo "unknown")
        echo "  Wi-Fi ($w): $ps"
    done
fi
if command -v ss >/dev/null 2>&1; then
    echo "  Active IdeaShare / RTP UDP 2222 / mDNS sockets:"
    ss -unpi -tnap 2>/dev/null | grep -E '4999|1444|2222|13333|51003|5353|IdeaShare' | sed 's/^/    /' || echo "    (none currently listening)"
fi
if command -v firewall-cmd >/dev/null 2>&1; then
    fw_zone=$(firewall-cmd --get-active-zones 2>/dev/null | head -n 2 | tr '\n' ' ')
    echo "  firewalld active zones: ${fw_zone:-unavailable}"
    firewall-cmd --list-services 2>/dev/null | sed 's/^/  firewalld services: /' || true
fi

echo ""
echo "[5] Huawei IdeaShare Key USB Dongle (12d1:f001)"
lsusb 2>/dev/null | grep -iE '12d1:f001|huawei' | sed 's/^/  /' || echo "  Dongle 12d1:f001 not detected on USB bus"
ls -la /etc/udev/rules.d/99-huawei-ideashare.rules 2>/dev/null | sed 's/^/  udev: /' || true

echo ""
echo "[6] Telemetry & Bridge Logs (${LOG_DIR})"
if [ -f "${TEL_LOG}" ]; then
    echo "  Last 5 telemetry windows (${TEL_LOG}):"
    tail -n 5 "${TEL_LOG}" | sed 's/^/    /'
else
    echo "  ${TEL_LOG}: not generated yet (starts automatically during Wayland sharing)"
fi
if [ -f "${PWCAP_LOG}" ]; then
    echo "  Last 5 lines of wayland_capture.log:"
    tail -n 5 "${PWCAP_LOG}" | sed 's/^/    /'
fi
if [ -f "${AUDIO_LOG}" ]; then
    echo "  Last 5 lines of audio_bridge.log:"
    tail -n 5 "${AUDIO_LOG}" | sed 's/^/    /'
fi

echo ""
echo "[7] Recent OS Journal / Kernel Warnings (PipeWire, Portal, USB)"
if command -v journalctl >/dev/null 2>&1; then
    journalctl --user -u pipewire -u wireplumber -u xdg-desktop-portal -p warning -n 5 --no-pager 2>/dev/null | sed 's/^/  /' || true
fi
dmesg 2>/dev/null | grep -iE '12d1|f001|xhci|drm|nvkm|amdgpu' | tail -n 5 | sed 's/^/  dmesg: /' || true
