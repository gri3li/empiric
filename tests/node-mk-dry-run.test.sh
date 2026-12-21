# empiric node mk --dry-run prints the node, attributes inferred, and writes
# nothing.
. "$(dirname "$0")/lib/lib.sh"
start
cd "$VFS"
out=$("$EMPIRIC" node mk nodes/z.pbtxt AddN --input y --input w --dry-run)
case $out in
*'key: "N" value { i: 2 }'*) ;;
*) fail "--dry-run: '$out'" ;;
esac
[ ! -e nodes/z.pbtxt ] || fail "--dry-run wrote the node"
