# Drafts keep their scope: mv of it takes them, rmdir is refused, and the scope
# stays when its last node goes.
. "$(dirname "$0")/lib/lib.sh"
start
mkdir "$VFS/nodes/s"
put "$VFS/nodes/s/a~" "text"
expect_error "Directory not empty" rmdir "$VFS/nodes/s"
mv "$VFS/nodes/s" "$VFS/nodes/t"
expect "$(cat "$VFS/nodes/t/a~")" "text" "the draft after mv of the scope"
rm "$VFS/nodes/t/.keep.pbtxt"
expect "$(names "$VFS/nodes/t")" "a~" "the scope with a draft only"
mv "$VFS/nodes/t" "$VFS/nodes/u"
expect "$(cat "$VFS/nodes/u/a~")" "text" "the draft after mv of its scope"
rm "$VFS/nodes/u/a~"
[ ! -e "$VFS/nodes/u" ] || fail "the empty scope is there"
