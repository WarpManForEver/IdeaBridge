#!/bin/bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
WORKSPACE_DIR="$(cd "${ROOT_DIR}/.." && pwd)"
DEB_HUAWEI="${1:-${WORKSPACE_DIR}/com.huawei.ideashare_7.06.1.83_amd64.deb}"
DEB_UOS="${2:-${WORKSPACE_DIR}/uos_x86_64.deb}"

DIST_DIR="${ROOT_DIR}/dist"
WORK_DIR="${ROOT_DIR}/.build_tmp"
APP_ROOT="${DIST_DIR}/opt/apps/com.huawei.ideashare"
FILES_DIR="${APP_ROOT}/files"
KEY_DIR="${APP_ROOT}/key"

echo "=== Building Huawei IdeaShare Fedora Port ==="
echo "  Main DEB (Projection Code 7.06.1.83): ${DEB_HUAWEI}"
echo "  Key  DEB (IdeaShare Key  7.06.1.03):  ${DEB_UOS}"
echo "  Output staging root:                  ${DIST_DIR}"

for f in "${DEB_HUAWEI}" "${DEB_UOS}"; do
    if [ ! -f "$f" ]; then
        echo "ERROR: Missing source package: $f" >&2
        exit 1
    fi
done

rm -rf "${WORK_DIR}" "${DIST_DIR}"
mkdir -p "${WORK_DIR}/huawei" "${WORK_DIR}/uos" "${DIST_DIR}"

echo "[1/7] Extracting source .deb archives..."
(cd "${WORK_DIR}/huawei" && ar x "${DEB_HUAWEI}" && mkdir -p data && tar -xf data.tar.* -C data)
(cd "${WORK_DIR}/uos"    && ar x "${DEB_UOS}"    && mkdir -p data && tar -xf data.tar.* -C data)

echo "[2/7] Staging IdeaShare 7.06.1.83 (Projection Code client)..."
mkdir -p "${APP_ROOT}" "${DIST_DIR}/usr/bin" "${DIST_DIR}/usr/share/applications" \
         "${DIST_DIR}/usr/share/icons/hicolor/scalable/apps" \
         "${DIST_DIR}/etc/udev/rules.d" \
         "${DIST_DIR}/usr/lib/firewalld/services"

cp -a "${WORK_DIR}/huawei/data/opt/apps/com.huawei.ideashare/." "${APP_ROOT}/"

rm -rf "${FILES_DIR}/lib/playlistformats"

echo "[3/7] Staging IdeaShare Key runtime (KeyAppProjection + USB HID 12d1:f001 + isolated 7.06.1.03 config)..."
mkdir -p "${KEY_DIR}/bin" "${KEY_DIR}/lib" "${KEY_DIR}/config"
cp -a "${WORK_DIR}/uos/data/opt/apps/com.huawei.ideashare/files/lib/." "${KEY_DIR}/lib/"
cp -a "${WORK_DIR}/uos/data/opt/apps/com.huawei.ideashare/files/config/." "${KEY_DIR}/config/"
python3 - "${KEY_DIR}/config/log_config.xml" <<'PY'
import sys
p = sys.argv[1]
txt = open(p, "r", encoding="utf-8").read()
txt = txt.replace("<cacheSize>524288</cacheSize>", "<cacheSize>1048576</cacheSize>")
txt = txt.replace("<cacheSize>131072</cacheSize>", "<cacheSize>524288</cacheSize>")
open(p, "w", encoding="utf-8").write(txt)
PY
rm -rf "${KEY_DIR}/lib/sqldrivers"

echo "[4/7] Unbundling conflicting glibc-2.34 / system libraries in favor of native Fedora libraries..."
unbundle_dir() {
    local target_lib="$1"
    local patterns=(
        "ld-linux-x86-64.so*"
        "libc.so*" "libm.so*" "libpthread.so*" "librt.so*" "libdl.so*"
        "libgcc_s.so*" "libstdc++.so*" "libgomp.so*"
        "libpulse.so*" "libpulse-simple.so*" "libpulsecommon-*" "libsndfile.so*"
        "libusb-1.0.so*"
        "libdbus-1.so*"
        "libX11.so*" "libX11-xcb.so*" "libXau.so*" "libXdmcp.so*"
        "libXext.so*" "libXfixes.so*" "libXinerama.so*" "libXrandr.so*" "libXrender.so*"
        "libxcb.so*" "libxcb-*.so*"
        "libxkbcommon.so*" "libxkbcommon-x11.so*"
        "libfontconfig.so*" "libfreetype.so*" "libexpat.so*" "libz.so*"
        "libcjson.so*"
        "libsqlite3.so*"
    )
    for pat in "${patterns[@]}"; do
        rm -f "${target_lib}"/${pat}
    done

    if [ -f /usr/lib64/libsqlite3.so.0 ]; then
        ln -sf /usr/lib64/libsqlite3.so.0 "${target_lib}/libsqlite3.so"
    fi
}

unbundle_dir "${FILES_DIR}/lib"
unbundle_dir "${KEY_DIR}/lib"

echo "[5/7] Compiling native Fedora compatibility shims and IdeaShareKey companion..."
gcc -shared -fPIC -O2 -Wall -Wextra \
    -Wl,-soname,libpulsecommon-2.34.so \
    -Wl,--version-script="${ROOT_DIR}/src/pulsecommon.map" \
    -o "${FILES_DIR}/lib/libpulsecommon-2.34.so" \
    "${ROOT_DIR}/src/pulsecommon_shim.c" \
    -Wl,--no-as-needed /usr/lib64/libpulse.so.0 /usr/lib64/libpulse-simple.so.0 -ldl -lpthread
cp -a "${FILES_DIR}/lib/libpulsecommon-2.34.so" "${KEY_DIR}/lib/libpulsecommon-2.34.so"

gcc -shared -fPIC -O2 -Wall -Wextra \
    -Wl,-soname,libpwcap.so.0 \
    -Wl,--version-script="${ROOT_DIR}/src/libpwcap.map" \
    -o "${FILES_DIR}/lib/libpwcap.so.0" \
    "${ROOT_DIR}/src/wayland_capture_bridge.c" \
    "${ROOT_DIR}/src/stdcxx_once_compat.c" \
    -ldl -lpthread
ln -sf libpwcap.so.0 "${FILES_DIR}/lib/libpwcap.so"
cp -a "${FILES_DIR}/lib/libpwcap.so.0" "${KEY_DIR}/lib/libpwcap.so.0"
ln -sf libpwcap.so.0 "${KEY_DIR}/lib/libpwcap.so"

gcc -O2 -Wall -Wextra \
    -o "${KEY_DIR}/bin/IdeaShareKey" \
    "${ROOT_DIR}/src/ideashare_key_app.c" \
    -L"${KEY_DIR}/lib" -Wl,--no-as-needed -lpwcap /usr/lib64/libXrandr.so.2 -ldl -lpthread \
    -Wl,--disable-new-dtags -Wl,-rpath,/opt/apps/com.huawei.ideashare/key/lib

echo "[6/7] Patching ELF PT_INTERP, RPATH, and DT_NEEDED for native Fedora glibc & Wayland capture..."
python3 "${ROOT_DIR}/tools/patch_elf_fedora.py" \
    --set-interp /lib64/ld-linux-x86-64.so.2 \
    --replace-needed libXdmcp.so.6=libpwcap.so.0 \
    --promote-needed libpwcap.so.0 \
    "${FILES_DIR}/bin/IdeaShare"

python3 "${ROOT_DIR}/tools/patch_elf_fedora.py" \
    --set-interp /lib64/ld-linux-x86-64.so.2 \
    "${FILES_DIR}/bin/IdeaShareRvrsCtl"

python3 "${ROOT_DIR}/tools/patch_elf_fedora.py" \
    --replace-needed libXdmcp.so.6=libpwcap.so.0 \
    --promote-needed libpwcap.so.0 \
    "${FILES_DIR}/lib/libidea_video_vlink.so" \
    "${FILES_DIR}/lib/libidea_video_master.so"

python3 "${ROOT_DIR}/tools/patch_elf_fedora.py" \
    --patch-vaddr 0x1a271c:740d:9090 \
    "${FILES_DIR}/lib/libidea_video_vlink.so"

python3 "${ROOT_DIR}/tools/patch_elf_fedora.py" \
    --promote-needed libpulsecommon-2.34.so \
    "${FILES_DIR}/lib/libidea_audio_dev_monitor.so" \
    "${FILES_DIR}/lib/libidea_audio_halai.so" \
    "${KEY_DIR}/lib/libidea_audio_dev_monitor.so" \
    "${KEY_DIR}/lib/libidea_audio_halai.so"

KEY_ELFS=()
while IFS= read -r -d '' f; do
    if head -c 4 "$f" 2>/dev/null | grep -q $'\x7fELF'; then
        KEY_ELFS+=("$f")
    fi
done < <(find "${KEY_DIR}/lib" -type f -print0)

python3 "${ROOT_DIR}/tools/patch_elf_fedora.py" \
    --set-rpath /opt/apps/com.huawei.ideashare/key/lib \
    "${KEY_ELFS[@]}"

python3 "${ROOT_DIR}/tools/patch_elf_fedora.py" \
    --replace-needed libXdmcp.so.6=libpwcap.so.0 \
    --promote-needed libpwcap.so.0 \
    "${KEY_DIR}/lib/libidea_video_vlink.so" \
    "${KEY_DIR}/lib/libidea_video_master.so"

python3 "${ROOT_DIR}/tools/patch_elf_fedora.py" \
    --patch-vaddr 0xbf21d:0f8598010000:909090909090 \
    "${KEY_DIR}/lib/libidea_video_vlink.so"

python3 "${ROOT_DIR}/tools/patch_elf_fedora.py" \
    --replace-cstr /opt/apps/com.huawei.ideashare/files/config=/opt/apps/com.huawei.ideashare/key/config \
    "${KEY_DIR}/lib/libidea_om_cust_util.so" \
    "${KEY_DIR}/lib/libidea_om_log_server.so"

python3 "${ROOT_DIR}/tools/patch_elf_fedora.py" \
    --replace-cstr /opt/apps/com.huawei.ideashare/files/config/=/opt/apps/com.huawei.ideashare/key/config/ \
    "${KEY_DIR}/lib/libidea_audio_engine.so"

echo "[7/7] Installing Fedora launchers, desktop entries, udev rules, and CLI symlinks..."
install -m 0755 "${ROOT_DIR}/packaging/ideashare.sh" "${FILES_DIR}/bin/ideashare.sh"
install -m 0755 "${ROOT_DIR}/packaging/reverse_detect.sh" "${FILES_DIR}/bin/reverse_detect.sh"
install -m 0755 "${ROOT_DIR}/tools/ideashare-diag.sh" "${FILES_DIR}/bin/ideashare-diag.sh"
install -m 0755 "${ROOT_DIR}/packaging/ideashare-key.sh" "${KEY_DIR}/bin/ideashare-key.sh"

install -m 0644 "${ROOT_DIR}/packaging/com.huawei.ideashare.desktop" \
    "${APP_ROOT}/entries/applications/com.huawei.ideashare.desktop"
install -m 0644 "${ROOT_DIR}/packaging/com.huawei.ideashare-key.desktop" \
    "${APP_ROOT}/entries/applications/com.huawei.ideashare-key.desktop"

ln -sf /opt/apps/com.huawei.ideashare/entries/applications/com.huawei.ideashare.desktop \
    "${DIST_DIR}/usr/share/applications/com.huawei.ideashare.desktop"
ln -sf /opt/apps/com.huawei.ideashare/entries/applications/com.huawei.ideashare-key.desktop \
    "${DIST_DIR}/usr/share/applications/com.huawei.ideashare-key.desktop"
ln -sf /opt/apps/com.huawei.ideashare/entries/icons/hicolor/scalable/apps/com.huawei.ideashare.svg \
    "${DIST_DIR}/usr/share/icons/hicolor/scalable/apps/com.huawei.ideashare.svg"

ln -sf /opt/apps/com.huawei.ideashare/files/bin/ideashare.sh "${DIST_DIR}/usr/bin/ideashare"
ln -sf /opt/apps/com.huawei.ideashare/files/bin/ideashare-diag.sh "${DIST_DIR}/usr/bin/ideashare-diag"
ln -sf /opt/apps/com.huawei.ideashare/key/bin/ideashare-key.sh "${DIST_DIR}/usr/bin/ideashare-key"

install -m 0644 "${ROOT_DIR}/packaging/99-huawei-ideashare.rules" \
    "${DIST_DIR}/etc/udev/rules.d/99-huawei-ideashare.rules"
install -m 0644 "${ROOT_DIR}/packaging/ideashare-firewalld.xml" \
    "${DIST_DIR}/usr/lib/firewalld/services/ideashare.xml"

rm -rf "${WORK_DIR}"

echo ""
echo "=== Build complete! ==="
echo "Staged Fedora port at: ${DIST_DIR}"
echo "To install system-wide on Fedora: sudo ${ROOT_DIR}/install-fedora.sh"
