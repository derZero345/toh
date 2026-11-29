#!/usr/bin/env bash
# End-to-end check of the ☰ menu: ☰ opens it, View > Hide the HUD hides the HUD, a click outside closes it,
# View > Parties… opens the Parties panel.
# Opens a window (needs Wayland or X11).
# Usage: tests/e2e_menu.sh   (or: make e2e)
set -euo pipefail
cd "$(dirname "$0")/.."
export TOH_SETTINGS=

out=${KEEP:-$(mktemp -d)}
[ -n "${KEEP:-}" ] || trap 'rm -rf "$out"' EXIT
mkdir -p "$out"
fail() { echo "FAIL: $*" >&2; exit 1; }
run() { timeout 60 ./toh --size 600x400 "$@" --exec "@quit" >> "$out/toh.log" 2>&1 || fail "toh exited with status $? (see $out/toh.log)"; }

# ☰ is the top square of the 32 px toolbox; the menu opens, View opens its entries, Hide the HUD hides the HUD
run --exec "@click 16 16" --exec "@wait 2" --exec "@panelrect menu menu.view $out/view.txt" \
    --exec "@clickpanel menu menu.view" --exec "@wait 2" --exec "@clickpanel menu.sub menu.view.hud" \
    --exec "@wait 2" --exec "@hudrect panel $out/hud.txt" --exec "@panelrect menu panel $out/closed.txt"
[ -s "$out/view.txt" ] || fail "☰ did not open the menu"
[ ! -s "$out/hud.txt" ] || fail "Hide the HUD did not hide the HUD"
grep -q 'no part "panel" of panel "menu"' "$out/toh.log" || fail "the menu stayed open after choosing an entry"

# a click on the map closes the menu
run --exec "@click 16 16" --exec "@wait 2" --exec "@click 400 300" --exec "@wait 2" \
    --exec "@panelrect menu panel $out/after.txt"
[ ! -s "$out/after.txt" ] || fail "a click outside did not close the menu"

# F1 opens the Controls help; Esc closes it
run --exec "@key f1" --exec "@wait 2" --exec "@panelrect help help.text $out/help.txt" --exec "@key escape" \
    --exec "@wait 2" --exec "@panelrect help panel $out/help-closed.txt"
[ -s "$out/help.txt" ] || fail "F1 did not open the Controls help"
[ ! -s "$out/help-closed.txt" ] || fail "Esc did not close the Controls help"

# View → Parties… opens the Parties panel
run --exec "@click 16 16" --exec "@wait 2" --exec "@clickpanel menu menu.view" --exec "@wait 2" \
    --exec "@clickpanel menu.sub menu.view.parties" --exec "@wait 2" --exec "@panelrect parties pa.0 $out/parties.txt"
[ -s "$out/parties.txt" ] || fail "View → Parties… did not open the panel (see $out/toh.log)"

echo "e2e menu: OK"
