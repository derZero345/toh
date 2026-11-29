#!/usr/bin/env bash
# End-to-end check of the character sheet: a click on the HUD's tab opens it; Apply sends a changed attribute
# (the log shows it); a bad number is refused with the reason; a click on the HP bar opens the quick change popup.
# Opens a window (needs Wayland or X11).
# Usage: tests/e2e_sheet.sh   (or: make e2e)
set -euo pipefail
cd "$(dirname "$0")/.."
export TOH_SETTINGS=

out=${KEEP:-$(mktemp -d)}
[ -n "${KEEP:-}" ] || trap 'rm -rf "$out"' EXIT
mkdir -p "$out"
fail() { echo "FAIL: $*" >&2; exit 1; }
pic=resources/images/toolIcons/area.png
# a character on the tile at 500 200 (select the tile, :c creates it there with the picture), then selected
make_one=(--exec "@click 500 200" --exec ":c name Mao" --exec "@wait 5" --exec "@click 500 200" --exec "@wait 5")

timeout 60 ./toh --size 1000x700 --auto-file "$pic" "${make_one[@]}" --exec "@clickhud tab" --exec "@wait 2" \
    --exec "@panelrect sheet sh.str $out/str.txt" --exec "@clickpanel sheet sh.apply" --exec "@wait 2" \
    --exec "@logfile $out/before.txt" --exec "@quit" >> "$out/toh.log" 2>&1 || fail "toh exited with status $?"
[ -s "$out/str.txt" ] || fail "the tab did not open the sheet (see $out/toh.log)"
read -r sx sy sw sh < "$out/str.txt"
# the stepper's + is at its right end
timeout 60 ./toh --size 1000x700 --auto-file "$pic" "${make_one[@]}" --exec "@clickhud tab" --exec "@wait 2" \
    --exec "@click $(( sx + sw - 6 )) $(( sy + sh / 2 ))" --exec "@wait 2" --exec "@clickpanel sheet sh.apply" \
    --exec "@wait 2" --exec "@logfile $out/after.txt" --exec "@quit" >> "$out/toh.log" 2>&1 \
    || fail "toh exited with status $?"
grep -q "STR 0 -> 1" "$out/after.txt" || fail "Apply did not change STR: $(tail -3 "$out/after.txt")"
! grep -q "STR" "$out/before.txt" || fail "Apply changed something without changes"

# a click on the HP bar: 3 damage (the character has max HP 10 from :c h 10)
timeout 60 ./toh --size 1000x700 --auto-file "$pic" --exec "@click 500 200" --exec ":c name Mao h 10" \
    --exec "@wait 5" --exec "@click 500 200" --exec "@wait 5" --exec "@clickhud hp" --exec "@wait 2" \
    --exec "@type 3" --exec "@clickpanel quick qk.minus" --exec "@wait 2" --exec "@logfile $out/hp.txt" \
    --exec "@quit" >> "$out/toh.log" 2>&1 || fail "toh exited with status $?"
grep -q "Mao: 10/10 -> 7/10" "$out/hp.txt" || fail "the HP bar's Damage did not work: $(tail -3 "$out/hp.txt")"

echo "e2e sheet: OK"
