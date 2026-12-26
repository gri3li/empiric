# A shell opens `> file`, closes a copy of it before it writes, then writes:
# only the written text is committed at the end. A commit at the first close
# would commit an empty text: for a node a refusal, for a function one
# with no signature, saved for a moment.
. "$(dirname "$0")/lib/lib.sh"
start
sh -c "printf 'op: \"AddV2\" input: \"x\" input: \"w\"' > '$VFS/nodes/y.pbtxt'"
expect "$(field "$VFS/nodes/y.pbtxt" op)" "AddV2" "the op of y"
! grep -q 'EMPIRICD   write' "$LOG" || fail "an empty text was committed"
