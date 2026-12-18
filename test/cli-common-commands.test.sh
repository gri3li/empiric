# The commands used most, mk, set, rm and run of empiric node, are at the root
# too, in "Common Commands:", as docker run is docker container run: the same
# command, so the same help and the same result; the other commands of
# empiric node are not there.
. "$(dirname "$0")/lib.sh"
start
cd "$VFS"
out=$("$EMPIRIC" --help)
for command in mk set rm run; do
    case $out in
    *"
Common Commands:
"*"  $command "*"
Management Commands:"*) ;;
    *) fail "empiric --help has no $command in Common Commands: $out" ;;
    esac
    expect "$("$EMPIRIC" "$command" --help | tail -n +2)" "$("$EMPIRIC" node "$command" --help | tail -n +2)" \
        "the help of $command at the root"
    expect "$("$EMPIRIC" "$command" --help | head -n 1)" \
        "$("$EMPIRIC" node "$command" --help | head -n 1 | sed 's/empiric node /empiric /')" \
        "the usage of $command at the root"
done
for command in inputs consumers feeds graph; do
    expect_error "not expected: $command" "$EMPIRIC" "$command" nodes/y.pbtxt
done
expect "$("$EMPIRIC" run nodes/y.pbtxt --input x=3)" "$("$EMPIRIC" node run nodes/y.pbtxt --input x=3)" \
    "empiric run is empiric node run"
expect_ok "$EMPIRIC" mk nodes/k.pbtxt Const -a value=1.5
expect "$("$EMPIRIC" run nodes/k.pbtxt)" "1.5" "a node of empiric mk"
expect_ok "$EMPIRIC" set nodes/k.pbtxt -a value=2.5
expect "$("$EMPIRIC" node run nodes/k.pbtxt)" "2.5" "a node of empiric set"
expect_ok "$EMPIRIC" rm nodes/k.pbtxt
[ -e nodes/k.pbtxt ] && fail "empiric rm left nodes/k.pbtxt"
true
