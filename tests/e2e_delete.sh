#!/usr/bin/env bash
# End-to-end check of the Delete tool (GM): Alt + D, a right click on a character or a wall asks first (Cancel
# keeps it, Delete removes it), a right click on an empty tile only says "Nothing to delete here".
# Opens a window (needs Wayland or X11) and uses ImageMagick.
# Usage: tests/e2e_delete.sh   (or: make e2e)
set -euo pipefail
cd "$(dirname "$0")/.."
export TOH_SETTINGS=

out=${KEEP:-$(mktemp -d)}
[ -n "${KEEP:-}" ] || trap 'rm -rf "$out"' EXIT
mkdir -p "$out"
fail() { echo "FAIL: $*" >&2; exit 1; }
# the 16x16 block around pixel X Y is darker than an empty tile: something stands there
occupied() {
    local v
    v=$(magick "$1" -crop 16x16+$(($2 - 8))+$(($3 - 8)) +repage -colorspace gray -format '%[fx:mean]' info:)
    awk -v v="$v" 'BEGIN { exit !(v < 0.8) }'
}
pic=resources/images/toolIcons/area.png

# a character on the tile at 300 300, a wall on the one at 500 300
timeout 60 ./toh --size 800x600 --auto-file "$pic" \
    --exec "@click 300 300" --exec ":c name Mao" --exec "@wait 5" --exec "@click 500 300" --exec ":w" --exec "@wait 5" \
    --exec "@click 650 500" --exec "@wait 30" --exec "@move 700 550" --exec "@wait 2" --exec "@shot $out/before.png" \
    --exec "@key alt+d" --exec "@wait 2" \
    --exec "@rclick 300 300" --exec "@wait 5" --exec "@panelrect dialog dialog.ok $out/ask1" \
    --exec "@clickpanel dialog dialog.cancel" --exec "@wait 5" --exec "@move 700 550" --exec "@wait 2" \
    --exec "@shot $out/kept.png" \
    --exec "@rclick 300 300" --exec "@wait 5" --exec "@clickpanel dialog dialog.ok" --exec "@wait 5" \
    --exec "@rclick 500 300" --exec "@wait 5" --exec "@panelrect dialog dialog.ok $out/ask2" \
    --exec "@clickpanel dialog dialog.ok" --exec "@wait 5" \
    --exec "@rclick 400 450" --exec "@wait 5" --exec "@panelrect dialog dialog.ok $out/ask3" \
    --exec "@move 700 550" --exec "@wait 2" --exec "@shot $out/after.png" \
    --exec "@logfile $out/log.txt" \
    --exec "@quit" > "$out/toh.log" 2>&1 || fail "toh exited with status $? (see $out/toh.log)"

occupied "$out/before.png" 300 300 && occupied "$out/before.png" 500 300 || fail "the character or the wall is missing"
[ -s "$out/ask1" ] || fail "a right click on the character with the Delete tool did not ask (see $out/toh.log)"
occupied "$out/kept.png" 300 300 || fail "Cancel deleted the character"
[ -s "$out/ask2" ] || fail "a right click on the wall did not ask"
! occupied "$out/after.png" 300 300 || fail "the character was not deleted"
! occupied "$out/after.png" 500 300 || fail "the wall was not deleted"
[ ! -s "$out/ask3" ] || fail "a right click on an empty tile asked something"
grep -q "Nothing to delete here" "$out/log.txt" || fail "the empty tile did not say \"Nothing to delete here\" (see $out/log.txt)"

echo "e2e delete tool: OK"
