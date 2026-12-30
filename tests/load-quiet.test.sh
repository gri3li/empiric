# TensorFlow, as it is loaded, writes a note on oneDNN to stderr, on some machines of
# x86_64 by default and on any with TF_ENABLE_ONEDNN_OPTS=1: neither command shows
# it. What else comes then is shown, such as a warning of a wrong value.
. "$(dirname "$0")/lib/lib.sh"
for command in "$EMPIRIC" "$EMPIRICD"; do
    name=$(basename "$command")
    expect "$(TF_ENABLE_ONEDNN_OPTS=1 "$command" --version 2>&1 >/dev/null)" "" "stderr of $name"
    case $(TF_ENABLE_ONEDNN_OPTS=wrong "$command" --version 2>&1 >/dev/null) in
    *"TF_ENABLE_ONEDNN_OPTS is not set to"*) ;;
    *) fail "$name hides a warning of TensorFlow" ;;
    esac
done
