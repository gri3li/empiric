# tfvfsd --help lists the options with their variables, and exits 0.
. "$(dirname "$0")/lib.sh"
out=$("$TFVFSD" --help)
for text in --graph TFVFS_GRAPH --mountpoint --port TFVFS_PORT --debug TF_CPP_MIN_LOG_LEVEL; do
    case $out in
    *"$text"*) ;;
    *) fail "--help has no $text" ;;
    esac
done
