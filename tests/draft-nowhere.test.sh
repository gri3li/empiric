# There are no drafts where no file can be changed: in the root, library/,
# resources/ and .empiric/, where one would only look saved.
. "$(dirname "$0")/lib/lib.sh"
start tests/data/square.pbtxt
for dir in "" library resources .empiric; do
    if touch "$VFS/$dir/draft" 2>/dev/null; then
        fail "a draft in $dir/"
    fi
done
expect "$(names "$VFS")" ".empiric library nodes resources" "the root"
