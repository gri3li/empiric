# The hint of a placeholder with no value names every placeholder the run
# needs, as empiric node show --feeds, not those --input gives.
. "$(dirname "$0")/lib/lib.sh"
start
cd "$VFS"
expect_ok "$EMPIRIC" node mk nodes/k.pbtxt Placeholder --attr dtype=int32
expect_ok "$EMPIRIC" node mk nodes/u.pbtxt Identity --input k
expect_error "hint: --input x=<float> --input k=<int32>" "$EMPIRIC" node run nodes/y.pbtxt --output u
expect_error "hint: --input k=<int32>" "$EMPIRIC" node run nodes/y.pbtxt --output u --input x=1
case $out in
*"x=<"*) fail "the hint names x, given: '$out'" ;;
esac
