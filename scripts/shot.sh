#!/usr/bin/env bash
# Starts one example under Xvfb, replays a few xdotool actions and saves
# a screenshot of the window.
#
# Usage: scripts/shot.sh <executable> <output.png> [light|dark] < actions
#
# Action lines (read from standard input, positions are relative to the window):
#   click X Y     move the mouse and click
#   key NAME      press a key (xdotool key names)
#   type TEXT     type text
#   sleep SECONDS wait
#   size W H      resize the window
#   focus TITLE   give the keyboard focus to the window with this title (a dialog)
#   snap FILE     save a screenshot of the whole screen (shows menus and dialogs)
set -euo pipefail

if [ "${1:-}" != "--inner" ]; then
    actions=$(cat || true)
    export SHOT_ACTIONS=$actions
    exec xvfb-run -a -s "-screen 0 1280x800x24" "$0" --inner "$@"
fi
shift

exe=$1
out=$2
mode=${3:-light}
actions=$SHOT_ACTIONS

run() {
    export XDG_CONFIG_HOME=${SHOT_CONFIG:-$(mktemp -d)} XDG_DATA_HOME=${SHOT_CONFIG:-$(mktemp -d)}/data GDK_BACKEND=x11 GSK_RENDERER=cairo NO_AT_BRIDGE=1 GTK_A11Y=none LIBGL_ALWAYS_SOFTWARE=1 GDK_DEBUG=no-portals
    if [ "$mode" = dark ]; then
        export GTK_THEME=Adwaita:dark
    fi
    # Optional window manager (SHOT_WM=openbox), to see real title bars and dialogs.
    wm_pid=""
    if [ -n "${SHOT_WM:-}" ]; then
        "$SHOT_WM" > /dev/null 2>&1 &
        wm_pid=$!
        sleep 1
    fi
    "$exe" > /dev/null 2>&1 &
    pid=$!
    trap 'kill "$pid" $wm_pid 2> /dev/null || true' EXIT
    wid=""
    for _ in $(seq 1 50); do
        # The program also owns a tiny helper window; take the real one.
        wid=""
        for candidate in $(xdotool search --pid "$pid" 2> /dev/null || true); do
            width=$(xdotool getwindowgeometry "$candidate" | sed -n 's/.*Geometry: \([0-9]*\)x.*/\1/p')
            if [ "${width:-0}" -gt 100 ]; then
                wid=$candidate
            fi
        done
        [ -n "$wid" ] && break
        sleep 0.1
    done
    [ -n "$wid" ] || { echo "no window found" >&2; kill "$pid"; exit 1; }
    sleep 1
    xdotool windowfocus "$wid" 2> /dev/null || true

    while read -r cmd a b; do
        [ -z "${cmd:-}" ] && continue
        case "$cmd" in
            click) xdotool mousemove --window "$wid" "$a" "$b" click 1; sleep 0.4 ;;
            key)   xdotool key "$a"; sleep 0.4 ;;
            type)  xdotool type --delay 40 -- "$a${b:+ $b}"; sleep 0.4 ;;
            sleep) sleep "$a" ;;
            focus) xdotool search --name "$a${b:+ $b}" windowfocus 2> /dev/null || true; sleep 0.3 ;;
            snap)  import -window root "$a" ;;
            size)  xdotool windowsize "$wid" "$a" "$b"; sleep 0.8 ;;
        esac
    done <<< "$actions"

    sleep 0.5
    import -window "$wid" "$out"
    kill "$pid" 2> /dev/null || true
    wait "$pid" 2> /dev/null || true
}
run
