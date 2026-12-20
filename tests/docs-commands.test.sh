# Every command of empiric has its section in docs/commands/<group>.md, a
# heading "## <group> <command>", and every long option of its --help is
# named in that file; every option of empiricd is in docs/commands/empiricd.md.
# The commands are found from the help of the root, so a new one is checked
# too.
. "$(dirname "$0")/lib/lib.sh"
DOCS=$ROOT/docs/commands
# commands <help>: the commands its help lists.
commands() {
    printf '%s\n' "$1" | awk '/Commands:$/ { on = 1; next } /^$/ { on = 0 } on && /^  [a-z]/ { sub(/,.*/, "", $1); print $1 }'
}
# options <help>: the long options its help lists, but --help and --version.
options() {
    printf '%s\n' "$1" | awk '/^Options:$/ { on = 1; next } /^[A-Z]/ { on = 0 } on && /^  / { print substr($0, 1, 34) }' |
        grep -oE -- '--[a-z][a-z-]*' | grep -vxE -- '--(help|version)' || true
}
# documented <file> <name> <help>: fails on an option of the help that the
# file does not name.
documented() {
    for option in $(options "$3"); do
        grep -qF -- "$option" "$1" || fail "$2: $option is not in ${1#"$ROOT"/}"
    done
}
[ -f "$DOCS/empiricd.md" ] || fail "no docs/commands/empiricd.md"
documented "$DOCS/empiricd.md" empiricd "$("$EMPIRICD" --help)"
root=$("$EMPIRIC" --help)
documented "$DOCS/README.md" empiric "$root"
for group in $(commands "$root"); do
    help=$("$EMPIRIC" "$group" --help)
    # A common command is listed at the root too: its group documents it.
    [ -n "$(commands "$help")" ] || continue
    file=$DOCS/$group.md
    [ -f "$file" ] || fail "empiric $group: no docs/commands/$group.md"
    grep -qF "](${group}.md)" "$DOCS/README.md" || fail "empiric $group: not linked from docs/commands/README.md"
    for command in $(commands "$help"); do
        grep -qxF "## $group $command" "$file" || fail "empiric $group $command: no section '## $group $command' in docs/commands/$group.md"
        documented "$file" "empiric $group $command" "$("$EMPIRIC" "$group" "$command" --help)"
    done
done
