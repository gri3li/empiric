# empiricd --help lists the arguments and the options, and exits 0. There are
# no variables of the environment: the command line is all there is.
. "$(dirname "$0")/lib/lib.sh"
out=$("$EMPIRICD" --help)
for text in 'source <path>' 'target <dir>' '-l, --listen <host:port>' '-v, --verbose' '-V, --version'; do
    case $out in
    *"$text"*) ;;
    *) fail "--help has no $text" ;;
    esac
done
case $out in
*"env:"* | *EMPIRIC_* | *--debug*) fail "--help names a variable or --debug: $out" ;;
esac
# -V: the version of TensorFlow, then of empiric, the same for both commands.
versions=$(printf 'tensorflow %s\nempiric %s' \
    "$(python3 -c 'import tensorflow as tf; print(tf.__version__)' 2>/dev/null)" \
    "${EMPIRIC_VERSION:-dev}")
expect "$("$EMPIRICD" --version)" "$versions" "empiricd --version"
expect "$("$EMPIRIC" --version)" "$versions" "empiric --version"
