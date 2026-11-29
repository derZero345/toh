#!/usr/bin/env bash
# End-to-end check of levels: Alt + L shows the Level tool's strip, a right drag puts tiles on level 1 and draws the
# lines and numbers, :lv reports and sets levels, L and the height tint change the picture, and a save keeps the
# levels. Opens a window (needs Wayland or X11) and uses ImageMagick.
# Usage: tests/e2e_levels.sh   (or: make e2e)
set -euo pipefail
cd "$(dirname "$0")/.."
export TOH_SETTINGS=

out=${KEEP:-$(mktemp -d)}
[ -n "${KEEP:-}" ] || trap 'rm -rf "$out"' EXIT
mkdir -p "$out"
fail() { echo "FAIL: $*" >&2; exit 1; }
# true if more than 50 pixels differ between two screenshots
changed() {
    local n
    n=$(magick compare -metric AE "$1" "$2" null: 2>&1 >/dev/null || true)
    awk -v n="${n%% *}" 'BEGIN { exit !(n + 0 > 50) }'
}
# the mean grey of the 16x16 block around pixel X Y
grey() { magick "$1" -crop 16x16+$(($2 - 8))+$(($3 - 8)) +repage -colorspace gray -format '%[fx:mean]' info:; }

timeout 90 ./toh --size 800x600 \
    --exec "@wait 30" --exec "@key alt+x" --exec "@move 700 550" --exec "@wait 2" --exec "@shot $out/before.png" \
    --exec "@key alt+l" --exec "@wait 2" --exec "@panelrect level.strip lt.level $out/strip.txt" \
    --exec "@move 700 550" --exec "@wait 2" --exec "@shot $out/tool_before.png" \
    --exec "@rdown 300 400" --exec "@rdrag 360 400" --exec "@rdrag 420 400" --exec "@rup 420 400" \
    --exec "@wait 5" --exec "@move 700 550" --exec "@wait 2" --exec "@shot $out/tool.png" \
    --exec "@key alt+x" --exec "@wait 2" --exec "@move 700 550" --exec "@wait 2" --exec "@shot $out/lines.png" \
    --exec "@key l" --exec "@wait 2" --exec "@shot $out/view.png" --exec "@key l" --exec "@wait 2" \
    --exec "@click 300 400" --exec "@wait 2" --exec ":lv" --exec ":lv 3" --exec ":lv" \
    --exec "@move 700 550" --exec "@wait 2" --exec "@shot $out/notint.png" \
    --exec ":lv tint on" --exec "@wait 2" --exec "@shot $out/tint.png" --exec ":lv tint off" --exec ":lv tint x" \
    --exec ":save $out/levels.tuhh" --exec ":load! $out/levels.tuhh" --exec "@wait 5" \
    --exec "@click 300 400" --exec "@wait 2" --exec ":lv" \
    --exec "@logfile $out/log.txt" \
    --exec "@quit" > "$out/toh.log" 2>&1 || fail "toh exited with status $? (see $out/toh.log)"

[ -s "$out/strip.txt" ] || fail "Alt + L did not show the level strip"
changed "$out/tool_before.png" "$out/tool.png" || fail "painting levels changed nothing on screen"
changed "$out/before.png" "$out/lines.png" || fail "no contour lines without the tool" # both with the Drag tool
changed "$out/lines.png" "$out/view.png" || fail "L did not show the level numbers"
grep -qE 'Level of \[-?[0-9]+\|-?[0-9]+\]: 1$' "$out/log.txt" || fail "the painted tile is not on level 1 (see $out/log.txt)"
grep -q "1 tile is now on level 3" "$out/log.txt" || fail ":lv 3 did not set the tile"
[ "$(grep -cE 'Level of \[-?[0-9]+\|-?[0-9]+\]: 3$' "$out/log.txt")" -ge 2 ] \
    || fail "the level was not 3, or was lost by saving and loading (see $out/log.txt)"
grep -qF "Usage: :lv tint [on|off]" "$out/log.txt" || fail ":lv tint x did not show the usage (see $out/log.txt)"
# the selection is only an outline, the tile's middle shows the light map (about 0.91 grey), so level 3's white
# tint adds only about 0.025
awk -v a="$(grey "$out/notint.png" 300 400)" -v b="$(grey "$out/tint.png" 300 400)" 'BEGIN { exit !(b > a + 0.015) }' \
    || fail "the height tint did not lighten the level 3 tile"

echo "e2e levels: OK"
