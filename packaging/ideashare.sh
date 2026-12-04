#!/bin/bash
set -u

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
APP_FILES_DIR="$(cd "${SCRIPT_DIR}/.." && pwd)"
IDEASHARE_EXECUTABLE_PATH="${APP_FILES_DIR}/bin"
IDEASHARE_LIBRARY_PATH="${APP_FILES_DIR}/lib"

REBOOT_RET_CODE=$((9527 % 256))

if [ -z "${IDEASHARE_WAYLAND_CAPTURE+x}" ]; then
    if [ "${XDG_SESSION_TYPE:-}" = "wayland" ] || [ -n "${WAYLAND_DISPLAY:-}" ]; then
        export IDEASHARE_WAYLAND_CAPTURE=1
    else
        export IDEASHARE_WAYLAND_CAPTURE=0
    fi
fi

if [ -z "${DISPLAY:-}" ] && [ -S /tmp/.X11-unix/X0 ]; then
    export DISPLAY=:0
fi

if [ "${IDEASHARE_LIBRARY_PATH}" != "/opt/apps/com.huawei.ideashare/files/lib" ]; then
    export LD_LIBRARY_PATH="${IDEASHARE_LIBRARY_PATH}${LD_LIBRARY_PATH:+:${LD_LIBRARY_PATH}}"
fi

reverse_pid=""
if [ "${XDG_SESSION_TYPE:-}" = "x11" ] && [ -x "${IDEASHARE_EXECUTABLE_PATH}/reverse_detect.sh" ]; then
    bash "${IDEASHARE_EXECUTABLE_PATH}/reverse_detect.sh" &
    reverse_pid=$!
fi

cleanup() {
    if [ -n "${reverse_pid}" ]; then
        kill "${reverse_pid}" 2>/dev/null || true
    fi
    rm -rf /tmp/.ideashare_socket* 2>/dev/null || true
}
trap cleanup EXIT INT TERM

cd "${IDEASHARE_LIBRARY_PATH}" || exit 1
ret=$REBOOT_RET_CODE
while [ "$ret" -eq "$REBOOT_RET_CODE" ]; do
    QT_PLUGIN_PATH="${IDEASHARE_LIBRARY_PATH}" \
    QT_QPA_PLATFORM=xcb \
    "${IDEASHARE_EXECUTABLE_PATH}/IdeaShare" "$@"
    ret=$?
done

exit "$ret"
