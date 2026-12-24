# --op-library of empiric op adds the ops of a library to the reference, which
# without it knows only those of TensorFlow.
. "$(dirname "$0")/lib/lib.sh"
build_op_library "$WORK/times_two.so"
expect_error "no op EmpiricTestTimesTwo" "$EMPIRIC" op show EmpiricTestTimesTwo
expect_ok "$EMPIRIC" op show --op-library "$WORK/times_two.so" EmpiricTestTimesTwo
"$EMPIRIC" op ls --op-library "$WORK/times_two.so" >"$WORK/ops"
grep -q '^EmpiricTestTimesTwo' "$WORK/ops" || fail "op ls has no EmpiricTestTimesTwo"
