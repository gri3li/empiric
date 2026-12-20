# empiric mount down of a directory that is not a mount of empiricd exits 1.
. "$(dirname "$0")/lib/lib.sh"
mkdir -p "$VFS"
expect_error "no mount of empiricd" "$EMPIRIC" mount down "$VFS"
