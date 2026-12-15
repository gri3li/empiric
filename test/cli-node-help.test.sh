# empiric lists its group node, and empiric node, with or without --help,
# lists the commands on a node file, and exits 0.
. "$(dirname "$0")/lib.sh"
case $("$EMPIRIC" --help) in
*"  node "*) ;;
*) fail "empiric --help has no node" ;;
esac
for args in "node" "node --help"; do
    # shellcheck disable=SC2086 # the words of $args are the arguments
    out=$("$EMPIRIC" $args) || fail "empiric $args: exit $?"
    for command in inputs consumers run; do
        case $out in
        *"  $command "*) ;;
        *) fail "empiric $args has no $command: $out" ;;
        esac
    done
done
