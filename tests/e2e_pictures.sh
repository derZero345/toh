#!/usr/bin/env bash
# End-to-end check of big pictures: a character's picture is kept at most 1024 px big, and a big background set while
# hosting is encoded in the background: the host's window goes on meanwhile, then host and player get it.
# Opens two windows (needs Wayland or X11) and uses ImageMagick. Usage: tests/e2e_pictures.sh (or: make e2e)
set -euo pipefail
cd "$(dirname "$0")/.."
export TOH_SETTINGS= TOH_NO_PORTMAP=1 TOH_RELAY=

out=${KEEP:-$(mktemp -d)}
[ -n "${KEEP:-}" ] || trap 'rm -rf "$out"' EXIT
mkdir -p "$out"
port=${TOH_TEST_PORT:-41295}
fail() { echo "FAIL: $*" >&2; exit 1; }
# is the map green at 300 100 in this screenshot? (without the background it is light grey)
has_map() {
    local rgb
    rgb=$(magick "$1" -crop 40x40+280+80 +repage -format '%[fx:mean.r] %[fx:mean.g]' info:)
    awk -v s="$rgb" 'BEGIN { split(s, c, " "); exit !(c[2] - c[1] > 0.15) }'
}

magick -size 3000x3000 plasma:green-darkgreen -depth 8 "$out/map.png"
magick -size 1500x1500 plasma:red-blue -depth 8 "$out/token.png"

timeout 60 ./toh --size 600x400 --auto-file "$out/token.png" --exec "@click 300 200" --exec ":c" \
    --exec ":save $out/token" --exec "@quit" > "$out/token.log" 2>&1 || fail "toh exited with status $? (see $out/token.log)"
at=$(grep -abo RIFF "$out/token.tuhh" | head -1 | cut -d: -f1)
[ -n "$at" ] || fail "the save holds no picture"
size=$(tail -c +$((at + 1)) "$out/token.tuhh" | magick identify -format '%wx%h' webp:-)
[ "$size" = 1024x1024 ] || fail "the 1500 px picture was saved as $size, not 1024x1024"

TOH_JOINCODE_FILE="$out/code" timeout 60 ./toh --size 600x400 --port "$port" --exec ":hud" --exec ":host --direct" \
    --exec "@waitnet 1" --exec ":b $out/map.png" --exec "@wait 3" --exec "@shot $out/meanwhile.png" \
    --exec "@logfile $out/meanwhile.txt" --exec "@wait 600" --exec "@shot $out/host.png" --exec "@touch $out/applied" \
    --exec "@waitfile $out/done" --exec "@quit" > "$out/host.log" 2>&1 &
host=$!
for _ in $(seq 100); do [ -s "$out/code" ] && break; sleep 0.1; done
[ -s "$out/code" ] || fail "no join code (see $out/host.log)"
timeout 60 ./toh --size 600x400 --exec ":hud" --exec ":join $(cat "$out/code") Bob" --exec "@waitnet 1" \
    --exec "@waitfile $out/applied" --exec "@wait 20" --exec "@shot $out/client.png" --exec "@touch $out/done" \
    --exec "@quit" > "$out/client.log" 2>&1 || fail "the client exited with status $? (see $out/client.log)"
wait "$host" || fail "the host exited with status $? (see $out/host.log)"

grep -q "Preparing the background for the players" "$out/meanwhile.txt" || fail "the host's log doesn't say that the background is prepared"
! has_map "$out/meanwhile.png" || fail "the host waited for the background's encoding"
has_map "$out/host.png" || fail "the host never got the background"
has_map "$out/client.png" || fail "the player never got the background"

echo "e2e pictures: OK"
