#!/bin/bash
set -u

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
KEY_DIR="$(cd "${SCRIPT_DIR}/.." && pwd)"
KEY_BIN="${KEY_DIR}/bin/IdeaShareKey"
KEY_LIB="${KEY_DIR}/lib"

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

export LD_LIBRARY_PATH="${KEY_LIB}${LD_LIBRARY_PATH:+:${LD_LIBRARY_PATH}}"

export QT_PLUGIN_PATH="${KEY_LIB}"
export QT_QPA_PLATFORM=xcb

cd "${KEY_LIB}" || exit 1
exec "${KEY_BIN}" "$@"
