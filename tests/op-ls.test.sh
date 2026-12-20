# empiric op ls lists the ops of TensorFlow by name, for pipes; with
# no mount.
. "$(dirname "$0")/lib/lib.sh"
names=$("$EMPIRIC" op ls | cut -f1)
echo "$names" | grep -qx MatMul || fail "no MatMul in the ops"
[ "$(echo "$names" | sort)" = "$names" ] || fail "the ops are not by name"
echo "$names" | grep -q '^_' && fail "an internal op without --all"
"$EMPIRIC" op ls --all | cut -f1 | grep -qx _Send || fail "no _Send with --all"
"$EMPIRIC" op ls --kernel | cut -f1 | grep -qx PyFunc && fail "PyFunc with --kernel"
echo "$names" | grep -qx PyFunc || fail "no PyFunc without --kernel"
# The group was ref, its commands ops and op: the names are gone.
expect_error "not expected: ref ops" "$EMPIRIC" ref ops
expect_error "not expected: ops" "$EMPIRIC" op ops
