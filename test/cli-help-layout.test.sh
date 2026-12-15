# --help is laid out by src/lib/cli11/formatter.h: "Usage:" first, long names
# in one column after "-x, ", the notes of an option in its description, no
# spaces at the ends of lines.
. "$(dirname "$0")/lib.sh"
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
case $out in
*"
Commands:
"*) ;;
*) fail "empiric --help has no Commands: $out" ;;
esac
if printf '%s\n' "$out" | grep -q ' $'; then
    fail "empiric --help has spaces at the ends of lines"
fi
