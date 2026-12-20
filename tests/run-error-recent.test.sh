# The error of a run is the error of this run alone: not the warnings that the
# server logged of other runs ("Recent warning and error logs"), nor the lines
# of its code ("=== Source Location Trace ==="). empiricd logs warnings with -v.
. "$(dirname "$0")/lib/lib.sh"
start tests/data/variables.pbtxt -v
cd "$VFS"
expect_ok "$EMPIRIC" node mk nodes/x.pbtxt Placeholder --attr dtype=float
expect_error "placeholder tensor 'x'" "$EMPIRIC" node run nodes/x.pbtxt
expect_error "uninitialized value v" "$EMPIRIC" node run nodes/v.pbtxt
case $out in
*"Recent warning"* | *"Source Location"* | *"'x'"* | *"From /job"*)
    fail "the error of v: '$out'"
    ;;
esac
