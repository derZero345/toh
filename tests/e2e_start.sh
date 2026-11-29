#!/usr/bin/env bash
# End-to-end check of the start screen and the Host / Join dialogs: Play closes the start screen; the GM hosts
# through the Host dialog (direct, on localhost), a player joins through the Join dialog, and their start screen
# closes once joined. Opens two windows (needs Wayland or X11).
# Usage: tests/e2e_start.sh   (or: make e2e)
set -euo pipefail
cd "$(dirname "$0")/.."
export TOH_SETTINGS= TOH_RELAY= TOH_NO_PORTMAP=1

out=${KEEP:-$(mktemp -d)}
[ -n "${KEEP:-}" ] || trap 'rm -rf "$out"' EXIT
mkdir -p "$out"
fail() { echo "FAIL: $*" >&2; exit 1; }
port=${TOH_TEST_PORT:-41297}

# 1. Play closes the start screen
timeout 60 ./toh --size 600x400 --start-screen --exec "@wait 2" --exec "@panelrect start start.play $out/play.txt" \
    --exec "@clickpanel start start.play" --exec "@wait 2" --exec "@panelrect start panel $out/after.txt" \
    --exec "@quit" >> "$out/toh.log" 2>&1 || fail "toh exited with status $?"
[ -s "$out/play.txt" ] || fail "no start screen"
[ ! -s "$out/after.txt" ] || fail "Play did not close the start screen"

# 2. host through the dialog (the relay is off, so it hosts directly), join through the other dialog
TOH_JOINCODE_FILE="$out/code" timeout 90 ./toh --size 600x400 --port "$port" --start-screen \
    --exec "@wait 2" --exec "@clickpanel start start.host" --exec "@wait 2" --exec "@clickpanel host host.ok" \
    --exec "@waitfile $out/code" --exec "@wait 5" --exec "@panelrect host host.copy $out/copy.txt" \
    --exec "@waitnet 1" --exec "@wait 5" --exec "@panelrect session.chip chip.btn $out/host-chip.txt" \
    --exec "@clickpanel session.chip chip.btn" --exec "@wait 2" --exec "@clickpanel session.chip.menu chip.players" \
    --exec "@wait 2" --exec "@panelrect players pl.1.kick $out/host-players.txt" \
    --exec "@touch $out/host-saw" --exec "@waitfile $out/client-done" --exec "@quit" \
    >> "$out/host.log" 2>&1 &
host=$!
for _ in $(seq 200); do [ -s "$out/code" ] && break; sleep 0.1; done
[ -s "$out/code" ] || fail "the Host dialog did not host (see $out/host.log)"
code=$(head -n1 "$out/code")
timeout 90 ./toh --size 600x400 --start-screen \
    --exec "@wait 2" --exec "@clickpanel start start.join" --exec "@wait 2" \
    --exec "@clickpanel join join.code" --exec "@type $code" --exec "@clickpanel join join.name" --exec "@type Bob" \
    --exec "@wait 2" --exec "@clickpanel join join.ok" --exec "@waitnet 0" --exec "@waitfile $out/host-saw" \
    --exec "@wait 10" --exec "@panelrect start panel $out/client-start.txt" \
    --exec "@panelrect join panel $out/client-join.txt" \
    --exec "@panelrect session.chip chip.btn $out/client-chip.txt" --exec "@clickpanel session.chip chip.btn" \
    --exec "@wait 2" --exec "@clickpanel session.chip.menu chip.leave" --exec "@wait 2" \
    --exec "@clickpanel dialog dialog.ok" --exec "@wait 5" --exec "@panelrect session.chip panel $out/client-gone.txt" \
    --exec "@logfile $out/client-log.txt" --exec "@touch $out/client-done" --exec "@quit" \
    >> "$out/client.log" 2>&1 || fail "the client exited with status $? (see $out/client.log)"
wait "$host" || fail "the host exited with status $? (see $out/host.log)"
[ -s "$out/host-chip.txt" ] || fail "no session chip on the host"
[ -s "$out/host-players.txt" ] || fail "the Players panel did not list the player with Kick"
[ -s "$out/client-chip.txt" ] || fail "no session chip on the client"
[ ! -s "$out/client-gone.txt" ] || fail "the chip stayed after leaving"
grep -q "You left the table." "$out/client-log.txt" || fail "the chip's Leave did not leave"
[ -s "$out/copy.txt" ] || fail "the Host dialog did not show the code"
[ ! -s "$out/client-start.txt" ] && [ ! -s "$out/client-join.txt" ] || fail "the dialogs stayed open after joining"

echo "e2e start: OK"
