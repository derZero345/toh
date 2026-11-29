#!/usr/bin/env bash
# End-to-end check of the hotbar: with a character on its turn, key 4 declares Recover; a right click on slot 8
# and Test block put it there, and settings.txt keeps it.
# Opens a window (needs Wayland or X11).
# Usage: tests/e2e_hotbar.sh   (or: make e2e)
set -euo pipefail
cd "$(dirname "$0")/.."

out=${KEEP:-$(mktemp -d)}
[ -n "${KEEP:-}" ] || trap 'rm -rf "$out"' EXIT
mkdir -p "$out"
rm -f "$out/settings.txt"
export TOH_SETTINGS="$out/settings.txt"
fail() { echo "FAIL: $*" >&2; exit 1; }
pic=resources/images/toolIcons/area.png

# :c name leaves nothing selected, so a click selects the character again before :c stamina
timeout 60 ./toh --size 1000x700 --auto-file "$pic" \
    --exec "@click 400 300" --exec ":c name Mao speed 4 maxstamina 8" --exec "@wait 5" \
    --exec "@click 400 300" --exec ":c stamina 2" --exec ":i" --exec ":i next" --exec "@click 400 300" \
    --exec "@wait 5" --exec "@key 4" --exec "@wait 5" --exec "@logfile $out/log.txt" \
    --exec "@hudrect hotbar.8 $out/slot8.txt" --exec "@quit" > "$out/toh.log" 2>&1 \
    || fail "toh exited with status $? (see $out/toh.log)"
grep -q "Mao declares Recover" "$out/log.txt" || fail "key 4 did not declare Recover (see $out/log.txt)"
read -r x y w h < "$out/slot8.txt"
cx=$((x + w / 2)); cy=$((y + h / 2))

timeout 60 ./toh --size 1000x700 --auto-file "$pic" \
    --exec "@click 400 300" --exec ":c name Mao" --exec "@wait 5" --exec "@click 400 300" --exec "@wait 5" \
    --exec "@rclick $cx $cy" --exec "@wait 2" --exec "@clickpanel hotbar.pick hb.8" --exec "@wait 2" \
    --exec "@quit" > "$out/toh2.log" 2>&1 || fail "toh exited with status $? (see $out/toh2.log)"
grep -q "^hotbar = .*block.test" "$out/settings.txt" || fail "the slot was not saved"

echo "e2e hotbar: OK"
