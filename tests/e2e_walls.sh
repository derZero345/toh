#!/usr/bin/env bash
# End-to-end check of the wall tool: Alt + W, the first right press asks for a picture (--auto-file answers),
# a right drag paints walls on the tiles it crosses, a Shift + right drag erases them.
# Opens a window (needs Wayland or X11).
# Usage: tests/e2e_walls.sh   (or: make e2e)
set -euo pipefail
cd "$(dirname "$0")/.."
export TOH_SETTINGS=

out=${KEEP:-$(mktemp -d)}
[ -n "${KEEP:-}" ] || trap 'rm -rf "$out"' EXIT
mkdir -p "$out"
fail() { echo "FAIL: $*" >&2; exit 1; }
occupied() {
    local v
    v=$(magick "$1" -crop 16x16+$(($2 - 8))+$(($3 - 8)) +repage -colorspace gray -format '%[fx:mean]' info:)
    awk -v v="$v" 'BEGIN { exit !(v < 0.8) }'
}
pic=resources/images/toolIcons/area.png

timeout 60 ./toh --size 800x600 --auto-file "$pic" \
    --exec "@key alt+w" --exec "@wait 2" \
    --exec "@panelrect wall.strip wt.change $out/strip.txt" \
    --exec "@move 300 400" --exec "@rdown 300 400" --exec "@rup 300 400" --exec "@wait 5" \
    --exec "@rdown 300 400" --exec "@rdrag 360 400" --exec "@rdrag 420 400" --exec "@rdrag 480 400" \
    --exec "@rdrag 540 400" --exec "@rup 540 400" \
    --exec "@wait 5" --exec "@move 600 500" --exec "@wait 2" --exec "@shot $out/painted.png" \
    --exec "@down lshift" --exec "@rdown 420 400" --exec "@rup 420 400" --exec "@up lshift" \
    --exec "@wait 5" --exec "@move 600 500" --exec "@wait 2" --exec "@shot $out/erased.png" \
    --exec "@quit" > "$out/toh.log" 2>&1 || fail "toh exited with status $? (see $out/toh.log)"

[ -s "$out/strip.txt" ] || fail "Alt + W did not show the wall strip"
occupied "$out/painted.png" 300 400 && occupied "$out/painted.png" 420 400 && occupied "$out/painted.png" 540 400 \
    || fail "the right drag did not paint"
! occupied "$out/erased.png" 420 400 || fail "Shift + right click did not erase"
occupied "$out/erased.png" 300 400 && occupied "$out/erased.png" 540 400 || fail "erasing removed too much"

echo "e2e walls: OK"
