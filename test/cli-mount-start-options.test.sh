# empiric mount start has every option of empiricd, and its arguments, as
# empiricd has them: the same line of --help, with the same default. --verbose
# of empiricd is --log-level of mount start, and --help, --version are of each
# command.
. "$(dirname "$0")/lib.sh"
start_help=$("$EMPIRIC" mount start --help)
# From a file, not a pipe: fail in a pipe would end only its subshell.
"$EMPIRICD" --help | grep -E '^  (-|source |target )' >"$WORK/lines"
while IFS= read -r line; do
    case $line in
    "  -v, --verbose "* | "  -h, --help "* | "  -V, --version "*) continue ;;
    esac
    case $start_help in
    *"$line"*) ;;
    *) fail "empiric mount start --help has no line '$line'" ;;
    esac
done <"$WORK/lines"
for text in "  -f, --log-file <file> " "  -e, --log-level <level> " "(default: info)"; do
    case $start_help in
    *"$text"*) ;;
    *) fail "empiric mount start --help has no '$text': $start_help" ;;
    esac
done
