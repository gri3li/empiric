# empiric lists its group mount, and empiric mount lists its commands and
# exits 0.
. "$(dirname "$0")/lib/lib.sh"
case $("$EMPIRIC" --help) in
*"  mount "*) ;;
*) fail "empiric --help has no mount" ;;
esac
out=$("$EMPIRIC" mount) || fail "empiric mount: exit $?"
for command in up down show ls; do
    case $out in
    *"  $command "*) ;;
    *) fail "empiric mount has no $command: $out" ;;
    esac
done
# show was status, as of board: the name is gone.
expect_error "not expected: status" "$EMPIRIC" mount status /mnt
expect_error "not expected: status" "$EMPIRIC" board status /mnt
