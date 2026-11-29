#!/usr/bin/env bash
# End-to-end check of keyboard-only play: an arrow key shows the cursor, Right Shift + Enter opens the tile menu,
# Down x3 + Enter chooses Create character, and the creation steps go by Enter (the name field), Shift + Tab + Enter
# (Next >) and Tab + Enter (Choose picture…) up to Create, which puts the character on that tile (the menu's tile:
# no placing step). Opens a window (needs Wayland or X11).
# Usage: tests/e2e_keyboard.sh   (or: make e2e)
set -euo pipefail
cd "$(dirname "$0")/.."
export TOH_SETTINGS=

out=${KEEP:-$(mktemp -d)}
[ -n "${KEEP:-}" ] || trap 'rm -rf "$out"' EXIT
mkdir -p "$out"
fail() { echo "FAIL: $*" >&2; exit 1; }
icon=resources/images/toolIcons/area.png
next() { printf -- '--exec\n@key lshift+tab\n--exec\n@wait 2\n--exec\n@key return\n--exec\n@wait 3\n'; }

mapfile -t steps < <(next; next; printf -- '--exec\n@key tab\n--exec\n@key return\n--exec\n@wait 3\n'; next; next)
timeout 60 ./toh --size 900x650 --auto-file "$icon" \
    --exec "@wait 5" --exec "@key down" --exec "@wait 2" --exec "@key rshift+return" --exec "@wait 20" \
    --exec "@radialpoint ring.1 $out/menu" \
    --exec "@key down" --exec "@key down" --exec "@key down" --exec "@key return" --exec "@wait 5" \
    --exec "@hudrect cc.name $out/name" --exec "@type Kiri" --exec "@key return" --exec "@wait 3" \
    "${steps[@]}" \
    --exec "@wait 5" --exec "@hudrect cc.start $out/start" --exec "@hudrect hotbar.1 $out/slot" \
    --exec "@logfile $out/log.txt" \
    --exec "@quit" > "$out/toh.log" 2>&1 || fail "toh exited with status $? (see $out/toh.log)"

[ -s "$out/menu" ] || fail "Right Shift + Enter did not open the tile menu"
[ -s "$out/name" ] || fail "Down x3 + Enter did not choose Create character"
[ ! -s "$out/start" ] && [ -s "$out/slot" ] || fail "the creation steps did not create the character (see $out/log.txt)"

echo "e2e keyboard: OK"
