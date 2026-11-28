#!/usr/bin/env bash
# End-to-end check of the settings file: the theme chosen with :t is written to it and used at the next start,
# a theme shown by :load is not remembered, and an unknown theme in the file falls back to the default; the UI scale
# (Ctrl + / Ctrl -) is remembered as ui_scale.
# Opens a window (needs Wayland or X11) and uses ImageMagick.
# Usage: tests/e2e_settings.sh   (or: make e2e)
set -euo pipefail
cd "$(dirname "$0")/.."

out=${KEEP:-$(mktemp -d)}
[ -n "${KEEP:-}" ] || trap 'rm -rf "$out"' EXIT
mkdir -p "$out"
export TOH_SETTINGS="$out/settings.txt"
fail() { echo "FAIL: $*" >&2; exit 1; }

# the colour of the empty map in the top right corner (the toolbox is left, the HUD at the bottom): "r g b" 0..255.
# The most common colour of a 40x40 area: the window manager may resize the window, and then a grid line can cross
# any small spot.
corner() { magick "$1" -gravity northeast -crop 40x40+8+8 +repage -depth 8 -format %c histogram:info: |
    sort -rn | head -n1 | sed -E 's/^[^(]*\(([0-9]+),([0-9]+),([0-9]+).*/\1 \2 \3/'; }
near() { awk -v s="$1" -v r="$2" -v g="$3" -v b="$4" 'BEGIN { split(s, c, " ");
    exit !((c[1]-r)^2 < 100 && (c[2]-g)^2 < 100 && (c[3]-b)^2 < 100) }'; }
run() { timeout 60 ./toh --size 400x300 "$@" --exec "@quit" >> "$out/toh.log" 2>&1 || fail "toh exited with status $? (see $out/toh.log)"; }

# 1. :t dark is written to the file; a save with another theme is made along the way
run --exec ":t red" --exec ":save $out/red.tuhh" --exec ":t dark" --exec "@wait 30" --exec "@shot $out/1.png"
grep -qx "theme = dark" "$out/settings.txt" || fail "the file does not say theme = dark: $(cat "$out/settings.txt")"
head -c1 "$out/settings.txt" | grep -q "#" || fail "the new file has no header comment"

# 2. the next start uses it (Dark: 0d1219)
run --exec "@wait 2" --exec "@shot $out/2.png"
near "$(corner "$out/2.png")" 13 18 25 || fail "the next start is not dark: $(corner "$out/2.png")"

# 3. :load shows the save's theme (Red: 101820) but doesn't change the remembered one
run --exec ":load $out/red.tuhh" --exec "@wait 30" --exec "@shot $out/3.png"
near "$(corner "$out/3.png")" 16 24 32 || fail ":load did not show the save's theme: $(corner "$out/3.png")"
grep -qx "theme = dark" "$out/settings.txt" || fail ":load changed the remembered theme"

# 4. lines the game doesn't know stay; an unknown theme falls back to Light (d0d0d0)
printf '# my notes\ntheme = nope\nother = 1\n' > "$out/settings.txt"
run --exec "@wait 2" --exec "@shot $out/4.png"
near "$(corner "$out/4.png")" 208 208 208 || fail "an unknown theme did not fall back to light: $(corner "$out/4.png")"
run --exec ":t green"
[ "$(cat "$out/settings.txt")" = "$(printf '# my notes\ntheme = green\nother = 1')" ] ||
    fail "the file lost lines: $(cat "$out/settings.txt")"

# 5. Ctrl + / Ctrl - steps are remembered as ui_scale and used at the next start (from 2, one Ctrl - leaves 1, not
#    -1). The keypad keys, because the key names "=" and "-" depend on the keyboard layout.
run --exec "@key ctrl+Keypad +" --exec "@key ctrl+Keypad +"
grep -qx "ui_scale = 2" "$out/settings.txt" || fail "two Ctrl + did not write ui_scale = 2: $(cat "$out/settings.txt")"
run --exec "@key ctrl+Keypad -"
grep -qx "ui_scale = 1" "$out/settings.txt" || fail "the next start did not use ui_scale = 2: $(cat "$out/settings.txt")"
# a value that isn't a whole number is ignored
sed -i 's/^ui_scale = .*/ui_scale = big/' "$out/settings.txt"
run --exec "@key ctrl+Keypad +"
grep -qx "ui_scale = 1" "$out/settings.txt" || fail "ui_scale = big was not ignored: $(cat "$out/settings.txt")"

# the Settings dialog (☰ → View → Settings…) changes and saves the theme and the pop-ups. A choice splits its width
# equally between its options, so option i of n is at x + w * (2i + 1) / (2n): Dark is option 5 of 7, Off 1 of 2.
# Both runs wait first: the window manager may resize the window after it opens, and the dialog is centred, so the
# rectangles measured in the first run only fit the second one once both have their final size.
dialog() { TOH_SETTINGS="$out/dialog.txt" timeout 60 ./toh --size 800x600 --exec "@wait 30" --exec "@click 16 16" \
    --exec "@wait 2" --exec "@clickpanel menu menu.view" --exec "@wait 2" \
    --exec "@clickpanel menu.sub menu.view.settings" --exec "@wait 2" "$@" --exec "@quit" >> "$out/toh.log" 2>&1 ||
    fail "toh exited with status $? (see $out/toh.log)"; }
dialog --exec "@panelrect settings set.theme $out/theme.txt" --exec "@panelrect settings set.toasts $out/toasts.txt"
[ -s "$out/theme.txt" ] || fail "☰ → View → Settings… did not open the dialog"
read -r tx ty tw th < "$out/theme.txt"
read -r ox oy ow oh < "$out/toasts.txt"
dialog --exec "@click $(( tx + tw * 11 / 14 )) $(( ty + th / 2 ))" --exec "@wait 2" \
       --exec "@click $(( ox + ow * 3 / 4 )) $(( oy + oh / 2 ))" --exec "@wait 2"
grep -qx "theme = dark" "$out/dialog.txt" || fail "the dialog did not save the theme: $(cat "$out/dialog.txt")"
grep -qx "toasts = off" "$out/dialog.txt" || fail "the dialog did not save the pop-ups: $(cat "$out/dialog.txt")"

echo "e2e settings: OK"
