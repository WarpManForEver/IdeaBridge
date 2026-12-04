#!/bin/bash
if [ "${XDG_SESSION_TYPE:-}" != "x11" ]; then
    exit 0
fi

if ! command -v xinput >/dev/null 2>&1 || ! command -v xrandr >/dev/null 2>&1; then
    exit 0
fi

touch_device="idea_virtual_touch"
initial_screen_conf=""

sleep 3
while true; do
    touch_id=$(xinput list 2>/dev/null | grep "${touch_device}" | grep -oP 'id=\K\d+' | head -n1)
    if [ -n "${touch_id}" ]; then
        current_screen_conf=$(xrandr 2>/dev/null)
        if [ "${current_screen_conf}" != "${initial_screen_conf}" ]; then
            current_screen=$(echo "${current_screen_conf}" | grep primary | awk '{print $1}')
            if [ -n "${current_screen}" ]; then
                xinput map-to-output "${touch_id}" "${current_screen}" 2>/dev/null || true
                sleep 10
                xinput map-to-output "${touch_id}" "${current_screen}" 2>/dev/null || true
                initial_screen_conf="${current_screen_conf}"
                xinput enable "${touch_id}" 2>/dev/null || true
            fi
        fi
    fi
    sleep 1
done
