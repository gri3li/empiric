# --help is laid out by src/inner/cli11/formatter.h: "Usage:" first, long names
# in one column after "-x, ", the notes of an option in its description, no
# spaces at the ends of lines; the commands of the root in "Common Commands:"
# first, then "Management Commands:", and those of a group in "Commands:".
. "$(dirname "$0")/lib/lib.sh"
out=$("$EMPIRIC" node run --help)
expect "$(printf '%s\n' "$out" | head -n 1)" "Usage: empiric node run [OPTIONS] node" "the first line"
for text in "
Positionals:
" "
Options:
" "  -i, --input <name>=<value> " "(repeatable)"; do
    case $out in
    *"$text"*) ;;
    *) fail "empiric node run --help has no '$text': $out" ;;
    esac
done
out=$("$EMPIRICD" --help)
for text in "  -l, --listen <host:port>  " "(default: 127.0.0.1:1561)"; do
    case $out in
    *"$text"*) ;;
    *) fail "empiricd --help has no '$text': $out" ;;
    esac
done
case $out in
*"[1561]"* | *"(Env:"*) fail "empiricd --help has its notes in the name column: $out" ;;
esac
out=$("$EMPIRIC" --help)
expect "$(printf '%s\n' "$out" | head -n 1)" "Usage: empiric [OPTIONS] [COMMAND]" "the usage of the root"
expect "$(printf '%s\n' "$out" | grep 'Commands:$')" "Common Commands:
Management Commands:" "the groups of commands of the root, in order"
expect "$(printf '%s\n' "$out" | sed -n '/^Management Commands:$/,$p' | awk 'NR > 1 { print $1 }')" "node
fn
mount
board
op
tensor" "the groups, those of no mount last"
case $("$EMPIRIC" node --help) in
*"
Commands:
  run "*) ;;
*) fail "empiric node --help has no Commands: $("$EMPIRIC" node --help)" ;;
esac
if printf '%s\n' "$out" | grep -q ' $'; then
    fail "empiric --help has spaces at the ends of lines"
fi
