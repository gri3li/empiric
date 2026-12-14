# empiricd --help lists the options with their variables, and exits 0.
. "$(dirname "$0")/lib.sh"
out=$("$EMPIRICD" --help)
for text in --graph EMPIRIC_GRAPH --mountpoint --port EMPIRIC_PORT --debug TF_CPP_MIN_LOG_LEVEL; do
    case $out in
    *"$text"*) ;;
    *) fail "--help has no $text" ;;
    esac
done
