# The descriptions in --help of every command of empiric, and of empiricd,
# are a sentence each: on one line, from a capital letter, with no period at
# the end; the notes the layout adds, "(repeatable; default: ...)", aside.
# The commands are found from the help of the root, so a new one is checked
# too.
. "$(dirname "$0")/lib/lib.sh"
# check <name> <help>: fails on a description that is not such a sentence.
check() {
    printf '%s\n' "$2" | awk -v name="$1" '
        NR == 3 { what = "the description"; text = $0 }
        NR > 3 && /^  / {
            if ($0 ~ /^                    /) { print name ": a description on two lines: " $0; bad = 1; next }
            what = "the line"; text = substr($0, 35)
        }
        NR >= 3 && (NR == 3 || /^  /) {
            sub(/ \([^()]*\)$/, "", text)
            if (text !~ /^[A-Z]/) { print name ": " what " starts with no capital: " $0; bad = 1 }
            if (text ~ /\.$/) { print name ": " what " ends with a period: " $0; bad = 1 }
        }
        END { exit bad }
    ' || fail "$1 --help has descriptions that are not one sentence each"
}
# commands <help>: the commands its help lists.
commands() {
    printf '%s\n' "$1" | awk '/Commands:$/ { on = 1; next } /^$/ { on = 0 } on && /^  [a-z]/ { sub(/,.*/, "", $1); print $1 }'
}
check empiricd "$("$EMPIRICD" --help)"
root=$("$EMPIRIC" --help)
check empiric "$root"
for group in $(commands "$root"); do
    help=$("$EMPIRIC" "$group" --help)
    check "empiric $group" "$help"
    for command in $(commands "$help"); do
        check "empiric $group $command" "$("$EMPIRIC" "$group" "$command" --help)"
    done
done
