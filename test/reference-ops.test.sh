# empiric reference ops lists the ops of TensorFlow by name, for pipes; with
# no mount.
. "$(dirname "$0")/lib.sh"
names=$("$EMPIRIC" ref ops | cut -f1)
echo "$names" | grep -qx MatMul || fail "no MatMul in the ops"
[ "$(echo "$names" | sort)" = "$names" ] || fail "the ops are not by name"
echo "$names" | grep -q '^_' && fail "an internal op without --all"
"$EMPIRIC" reference ops --all | cut -f1 | grep -qx _Send || fail "no _Send with --all"
"$EMPIRIC" ref ops --kernel | cut -f1 | grep -qx PyFunc && fail "PyFunc with --kernel"
echo "$names" | grep -qx PyFunc || fail "no PyFunc without --kernel"
