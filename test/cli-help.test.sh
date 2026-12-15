# empiricd --help lists the arguments and the options, and exits 0. There are
# no variables of the environment: the command line is all there is.
. "$(dirname "$0")/lib.sh"
out=$("$EMPIRICD" --help)
for text in 'source <path>' 'target <dir>' '--listen <host:port>' '-v, --verbose'; do
    case $out in
    *"$text"*) ;;
    *) fail "--help has no $text" ;;
    esac
done
case $out in
*"env:"* | *EMPIRIC_* | *--debug*) fail "--help names a variable or --debug: $out" ;;
esac
