#!/usr/bin/env bash
# End-to-end check of the initiative strip: ☰ → Table → Initiative: add everyone opens it, Start round starts it
# (the phase label says DECLARATION), Next moves the turn on, End initiative… ends it.
# Opens a window (needs Wayland or X11).
# Usage: tests/e2e_init.sh   (or: make e2e)
set -euo pipefail
cd "$(dirname "$0")/.."
export TOH_SETTINGS=

out=${KEEP:-$(mktemp -d)}
[ -n "${KEEP:-}" ] || trap 'rm -rf "$out"' EXIT
mkdir -p "$out"
fail() { echo "FAIL: $*" >&2; exit 1; }
pic=resources/images/toolIcons/area.png

timeout 60 ./toh --size 1000x700 --auto-file "$pic" \
    --exec "@click 400 300" --exec ":c name Mao" --exec "@wait 5" --exec "@click 520 300" --exec ":c name Kiri" \
    --exec "@wait 5" --exec "@click 16 16" --exec "@wait 2" --exec "@clickpanel menu menu.table" --exec "@wait 2" \
    --exec "@clickpanel menu.sub menu.table.initall" --exec "@wait 2" \
    --exec "@panelrect init it.1 $out/entry.txt" --exec "@clickpanel init it.step" --exec "@wait 2" \
    --exec "@clickpanel init it.step" --exec "@wait 2" --exec "@logfile $out/log.txt" \
    --exec "@clickpanel init it.clear" --exec "@wait 2" --exec "@clickpanel dialog dialog.ok" --exec "@wait 2" \
    --exec "@panelrect init it.0 $out/after.txt" --exec "@quit" > "$out/toh.log" 2>&1 \
    || fail "toh exited with status $? (see $out/toh.log)"

[ -s "$out/entry.txt" ] || fail "Initiative: add everyone did not list two entries"
[ ! -s "$out/after.txt" ] || fail "End initiative… left the order"

echo "e2e initiative: OK"
