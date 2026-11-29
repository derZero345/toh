#!/usr/bin/env bash
# End-to-end check of the ☰ menu: ☰ opens it, View > Hide the HUD hides the HUD, a click outside closes it,
# View > Parties… opens the Parties panel, Table > Delete all walls… asks and deletes them, Table > Switch to …
# hexes turns the grid, View > Waypoints… > Go to moves the view, Table > Turn on test mode turns it on.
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

# ☰ → Table → Delete all walls… asks, Delete deletes: two walls (a tile, :w, twice), then the menu
# (the wait first: the window manager may resize the window in the first frames)
occupied() {
    local v
    v=$(magick "$1" -crop 16x16+$(($2 - 8))+$(($3 - 8)) +repage -colorspace gray -format '%[fx:mean]' info:)
    awk -v v="$v" 'BEGIN { exit !(v < 0.8) }'
}
run --auto-file resources/images/toolIcons/area.png --exec "@wait 30" --exec "@click 300 200" --exec ":w" \
    --exec "@wait 5" --exec "@click 420 200" --exec ":w" --exec "@wait 5" --exec "@click 500 380" \
    --exec "@wait 2" --exec "@shot $out/walls.png" --exec "@click 16 16" --exec "@wait 2" \
    --exec "@clickpanel menu menu.table" --exec "@wait 2" --exec "@clickpanel menu.sub menu.table.walls" \
    --exec "@wait 2" --exec "@panelrect dialog dialog.ok $out/del.txt" --exec "@clickpanel dialog dialog.ok" \
    --exec "@wait 5" --exec "@shot $out/nowalls.png"
[ -s "$out/del.txt" ] || fail "Delete all walls… did not ask"
occupied "$out/walls.png" 300 200 || fail "no wall to delete (see $out/toh.log)"
! occupied "$out/nowalls.png" 300 200 || fail "Delete all walls… left the wall"

# ☰ → Table → Switch to … hexes: the grid turns (the same tile's centre moves); the wait first, as above
run --exec "@wait 30" --exec "@shot $out/grid-before.png" --exec "@click 16 16" --exec "@wait 2" \
    --exec "@clickpanel menu menu.table" --exec "@wait 2" --exec "@shot $out/grid-menu.png" \
    --exec "@clickpanel menu.sub menu.table.grid" --exec "@wait 5" --exec "@shot $out/grid-after.png"
[ "$(magick compare -metric AE "$out/grid-before.png" "$out/grid-after.png" null: 2>&1 | cut -d' ' -f1)" != 0 ] \
    || fail "Switch to … hexes did not change the grid"

# View → Waypoints…, Go to row 20 column 20: the view moves (the grid shifts); the wait first, as above
run --exec "@wait 30" --exec "@shot $out/wp-before.png" --exec "@click 16 16" --exec "@wait 2" \
    --exec "@clickpanel menu menu.view" --exec "@wait 2" --exec "@clickpanel menu.sub menu.view.waypoints" \
    --exec "@wait 2" --exec "@clickpanel waypoints wp.row" --exec "@type 20" --exec "@clickpanel waypoints wp.col" \
    --exec "@type 20" --exec "@wait 2" --exec "@shot $out/wp-panel.png" --exec "@clickpanel waypoints wp.go" \
    --exec "@wait 5" --exec "@clickpanel waypoints tab.close" --exec "@wait 2" --exec "@shot $out/wp-after.png"
[ "$(magick compare -metric AE "$out/wp-before.png" "$out/wp-after.png" null: 2>&1 | cut -d' ' -f1)" != 0 ] \
    || fail "Go to did not move the view"

# ☰ → Table → Turn on test mode: the log says so
run --exec "@click 16 16" --exec "@wait 2" --exec "@clickpanel menu menu.table" --exec "@wait 2" \
    --exec "@clickpanel menu.sub menu.table.tm" --exec "@wait 2" --exec "@logfile $out/tm.txt"
grep -q "Test mode on" "$out/tm.txt" || fail "Turn on test mode did not turn it on: $(tail -3 "$out/tm.txt")"

echo "e2e menu: OK"
