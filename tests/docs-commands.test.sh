# Every long option of empiricd is in docs/commands/empiricd.md, and each of its
# descriptions is a sentence: from a capital letter, with no period at the end.
# Those of empiric are checked by router_test.cc.
. "$(dirname "$0")/lib/lib.sh"
help=$("$EMPIRICD" --help)
for option in $(printf '%s\n' "$help" | grep '^  -' | grep -oE -- '--[a-z][a-z-]*' | sort -u); do
    grep -qF -- "$option" docs/commands/empiricd.md || fail "$option is not in docs/commands/empiricd.md"
done
bad=$(printf '%s\n' "$help" | grep '^  ' | cut -c35- | sed 's/ ([^()]*)$//' | grep -vE '^[A-Z].*[^.]$' || true)
expect "$bad" "" "the descriptions that are not a sentence"
