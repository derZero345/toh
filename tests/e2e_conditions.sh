#!/usr/bin/env bash
# End-to-end check of conditions: :cd gives them (stacking, cancelling, the question when several could cancel, one
# that points at another character), the HUD shows chips, a chip opens the Conditions card, its Add… lists the
# rulebook's conditions, and a save keeps them. Opens a window (needs Wayland or X11).
# Usage: tests/e2e_conditions.sh   (or: make e2e)
set -euo pipefail
cd "$(dirname "$0")/.."
export TOH_SETTINGS=

out=${KEEP:-$(mktemp -d)}
[ -n "${KEEP:-}" ] || trap 'rm -rf "$out"' EXIT
mkdir -p "$out"
fail() { echo "FAIL: $*" >&2; exit 1; }
pic=resources/images/toolIcons/area.png

timeout 90 ./toh --size 1000x700 --auto-file "$pic" \
    --exec "@click 500 400" --exec ":c name Bob" --exec "@wait 5" \
    --exec "@click 500 200" --exec ":c name Mao" --exec "@wait 5" --exec "@click 500 200" --exec "@wait 5" \
    --exec ":cd list" --exec ":cd add hungry 2" --exec ":cd add fed" \
    --exec ":cd add frightened to Bob" --exec ":cd add confused 2" --exec ":cd add focused 1" --exec "@wait 2" \
    --exec "n" --exec "@wait 2" --exec ":cd add prone" --exec "@wait 5" \
    --exec "@hudrect cond.0 $out/chip.txt" --exec "@hudrect cond.3 $out/chip4.txt" \
    --exec "@clickhud cond.0" --exec "@wait 3" --exec "@panelrect conditions cd.add $out/card.txt" \
    --exec "@clickpanel conditions cd.add" --exec "@wait 3" --exec "@panelrect cond.add ca.26 $out/add.txt" \
    --exec "@shot $out/add.png" --exec "@key escape" --exec "@wait 2" \
    --exec ":save $out/conds.tuhh" --exec ":load! $out/conds.tuhh" --exec "@wait 5" \
    --exec "@click 500 200" --exec "@wait 5" --exec ":cd" \
    --exec "@logfile $out/log.txt" --exec "@quit" > "$out/toh.log" 2>&1 || fail "toh exited with status $? (see $out/toh.log)"

grep -q "^stable-footed: Stable Footed (a value)$" "$out/log.txt" || fail ":cd list does not list Stable Footed (see $out/log.txt)"
grep -q "^mad: Mad (just there, points at a character)$" "$out/log.txt" || fail ":cd list does not list Mad"
grep -q "^Mao: Hungry 2$" "$out/log.txt" || fail ":cd add hungry 2 did not give Hungry 2 (see $out/log.txt)"
grep -q "^Mao: no conditions$" "$out/log.txt" || fail "Fed did not cancel Hungry 2"
# Focused 1 opposes Frightened and Confused: the question asks about Frightened first, "n" cancels Confused
grep -q "^Mao: Frightened 1 → Bob, Confused 1$" "$out/log.txt" || fail "the answer n did not cancel Confused (see $out/log.txt)"
[ -s "$out/chip.txt" ] || fail "the HUD shows no condition chip"
[ ! -s "$out/chip4.txt" ] || fail "the HUD shows a fourth chip for three conditions"
[ -s "$out/card.txt" ] || fail "a click on a chip did not open the Conditions card"
[ -s "$out/add.txt" ] || fail "Add… does not list 27 conditions"
[ "$(grep -c "^Mao: Frightened 1 → Bob, Confused 1, Prone$" "$out/log.txt")" -ge 2 ] \
    || fail "the conditions were not kept by saving and loading (see $out/log.txt)"

echo "e2e conditions: OK"
