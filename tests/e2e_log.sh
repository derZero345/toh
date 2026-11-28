#!/usr/bin/env bash
# End-to-end check of the messages without the console: log lines pop up as toasts while the log is hidden, the
# log button at the bottom of the toolbox opens the log view (no more toasts then), and the console shows none.
# Opens a window (needs Wayland or X11).
# Usage: tests/e2e_log.sh   (or: make e2e)
set -euo pipefail
cd "$(dirname "$0")/.."
export TOH_SETTINGS=

out=${KEEP:-$(mktemp -d)}
[ -n "${KEEP:-}" ] || trap 'rm -rf "$out"' EXIT
mkdir -p "$out"
fail() { echo "FAIL: $*" >&2; exit 1; }
run() { timeout 60 ./toh --size 400x300 "$@" --exec "@quit" >> "$out/toh.log" 2>&1 || fail "toh exited with status $? (see $out/toh.log)"; }

# 1. a line logged with the console closed is a toast
run --exec ":t dark" --exec ":t nope" --exec "@wait 2" --exec "@toastfile $out/1.txt"
grep -q "nope" "$out/1.txt" || fail "no toast for the log line: $(cat "$out/1.txt")"

# 2. the log button (the bottom square of the toolbox; @clicklogbutton finds it, since the window manager may resize
#    the window) opens the log view: no toasts
run --exec "@clicklogbutton" --exec "@wait 2" --exec ":t nope" --exec "@wait 2" --exec "@toastfile $out/2.txt" \
    --exec "@shot $out/2.png"
[ ! -s "$out/2.txt" ] || fail "toasts while the log view is open: $(cat "$out/2.txt")"

# 3. a second click closes it again (the open log view shortens the toolbox strip, so the button moves up)
run --exec "@clicklogbutton" --exec "@wait 2" --exec "@clicklogbutton" --exec "@wait 2" --exec ":t nope" \
    --exec "@wait 2" --exec "@toastfile $out/3.txt"
grep -q "nope" "$out/3.txt" || fail "no toast after closing the log view"

# 4. the open console (with its log) shows no toasts
run --exec "@key ctrl+return" --exec "@wait 2" --exec ":t nope" --exec "@wait 2" --exec "@toastfile $out/4.txt"
[ ! -s "$out/4.txt" ] || fail "toasts while the console is open"

echo "e2e log: OK"
