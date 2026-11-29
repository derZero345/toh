#!/usr/bin/env bash
# End-to-end check of the dice tray: ☰ → View → Dice tray opens it, d20 rolls 1d20 (the log says so), a typed
# 3d6+2 rolls that, and a wrong spec rolls nothing.
# Opens a window (needs Wayland or X11).
# Usage: tests/e2e_dice.sh   (or: make e2e)
set -euo pipefail
cd "$(dirname "$0")/.."
export TOH_SETTINGS=

out=${KEEP:-$(mktemp -d)}
[ -n "${KEEP:-}" ] || trap 'rm -rf "$out"' EXIT
mkdir -p "$out"
fail() { echo "FAIL: $*" >&2; exit 1; }

timeout 60 ./toh --size 1000x700 \
    --exec "@click 16 16" --exec "@wait 2" --exec "@clickpanel menu menu.view" --exec "@wait 2" \
    --exec "@clickpanel menu.sub menu.view.dice" --exec "@wait 2" \
    --exec "@clickpanel dice dt.d20" --exec "@wait 2" \
    --exec "@clickpanel dice dt.text" --exec "@type 3d6+2" --exec "@key Return" --exec "@wait 2" \
    --exec "@clickpanel dice dt.text" --exec "@type zz" --exec "@key Return" --exec "@wait 2" \
    --exec "@logfile $out/log.txt" \
    --exec "@quit" > "$out/toh.log" 2>&1 || fail "toh exited with status $? (see $out/toh.log)"

grep -q "You rolled 1d20: " "$out/log.txt" || fail "d20 did not roll"
grep -q "You rolled 3d6+2: " "$out/log.txt" || fail "the typed spec did not roll"
[ "$(grep -c "rolled" "$out/log.txt")" = 2 ] || fail "a wrong spec rolled something"
grep -q "Wrong dice syntax" "$out/log.txt" || fail "a wrong spec gave no message"

echo "e2e dice: OK"
