#!/usr/bin/env bash
# Checks the control guides against the code (see CLAUDE.md):
# 1. every console command (src/console.c, COMMANDS) is named in gmcontrols.md, in its The console section and in
#    README.md;
# 2. every fixed ☰ label (src/menu_ui.c) is named in gmcontrols.md;
# 3. gmcontrols.md's contents list matches its section headings;
# 4. playercontrols.md names console commands only in its last numbered section, The console.
# Usage: tests/guides_check.sh   (or: make test)
set -euo pipefail
cd "$(dirname "$0")/.."
fail=0
bad() { echo "guides: $*" >&2; fail=1; }
# true if file $2 names the command $1 in backticks: `:c`, `:c name`, `:load[!]`, `tp <name>`
names() { grep -qE "\`$1[][\` !]" "$2"; }

# 1. the commands' short forms (:q, :c, …, tp)
mapfile -t cmds < <(awk '/^static const CommandDef COMMANDS\[\] = \{/ { p = 1; next } p && /^\};/ { p = 0 } p' \
    src/console.c | grep -o '{ "[a-z]*", "[^"]*"' | sed 's/.*, "\(.*\)"/\1/')
[ "${#cmds[@]}" -ge 28 ] || bad "found only ${#cmds[@]} commands in src/console.c (COMMANDS moved?)"
console_sec=$(awk '/^## [0-9]+\. / { p = /^## [0-9]+\. The console$/ } p' gmcontrols.md)
[ -n "$console_sec" ] || bad "gmcontrols.md has no section \"The console\""
for c in "${cmds[@]}"; do
    names "$c" gmcontrols.md || bad "gmcontrols.md does not name $c"
    names "$c" README.md || bad "README.md does not name $c"
    names "$c" <(printf '%s\n' "$console_sec") || bad "gmcontrols.md's The console has no index row for $c"
done

# 2. the ☰ labels with a fixed text (labels from a function, e.g. "Show the log", are left out)
mapfile -t labels < <(grep -o '{ "menu\.[a-z.]*", "[^"]*"' src/menu_ui.c | sed 's/.*, "\(.*\)"/\1/; s/ >$//')
[ "${#labels[@]}" -ge 5 ] || bad "found only ${#labels[@]} ☰ labels in src/menu_ui.c (MenuItem changed?)"
for l in "${labels[@]}"; do
    grep -qF "$l" gmcontrols.md || bad "gmcontrols.md does not name the ☰ entry \"$l\""
done

# 3. the contents list: "N. [Title](#anchor)" for every "## N. Title"
while IFS= read -r h; do
    n=${h#\#\# }; num=${n%%.*}; title=${n#*. }
    anchor=$(printf '%s' "$num $title" | tr 'A-Z' 'a-z' | sed 's/[^a-z0-9 -]//g; s/ /-/g')
    grep -qF "$num. [$title](#$anchor)" gmcontrols.md || bad "gmcontrols.md's contents miss \"$num. [$title](#$anchor)\""
done < <(grep -E '^## [0-9]+\. ' gmcontrols.md)

# 4. playercontrols.md: console commands only in the last numbered section
first=$(grep -nE '^## [0-9]+\. ' playercontrols.md | head -1 | cut -d: -f1)
last=$(grep -nE '^## [0-9]+\. ' playercontrols.md | tail -1 | cut -d: -f1)
sed -n "${last}p" playercontrols.md | grep -qE '^## [0-9]+\. The console$' \
    || bad "playercontrols.md's last section must be \"The console\""
if awk -v a="$first" -v b="$last" 'NR >= a && NR < b && /`(:[a-z]|tp )/ { print "playercontrols.md:" NR ": " $0; f = 1 }
        END { exit !f }' playercontrols.md >&2; then
    bad "playercontrols.md names console commands outside The console (lines above)"
fi

[ "$fail" = 0 ] || exit 1
echo "guides: OK"
