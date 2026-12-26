# The commands of empiric node, show, mk, ch and rm, are at the root too,
# in "Common Commands:", in that order, by use, as docker run is docker
# container run: the same command, so the same help and the same result.
# check, of the whole graph, comes after them and is of the root only.
# run is of node only.
. "$(dirname "$0")/lib/lib.sh"
start
cd "$VFS"
out=$("$EMPIRIC" --help)
for command in show mk ch rm; do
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
expect "$(printf '%s\n' "$out" | sed -n '/^Common Commands:$/,/^$/p' | awk 'NF { print $1 }' | tail -n +2)" \
    "show
mk
ch
rm
check" "the common commands, by use"
expect "$("$EMPIRIC" node --help | sed -n '/^Commands:$/,$p' | awk 'NF { print $1 }' | tail -n +2)" "run
show
mk
ch
rm" "the commands of node, in the same order"
expect "$("$EMPIRIC" show --field op nodes/y.pbtxt)" "Mul" "empiric show is empiric node show"
expect_error "not expected: run" "$EMPIRIC" run nodes/y.pbtxt --input x=3
expect_ok "$EMPIRIC" mk nodes/k.pbtxt Const --attr value=1.5
expect "$("$EMPIRIC" node run nodes/k.pbtxt)" "1.5" "a node of empiric mk"
expect_ok "$EMPIRIC" ch nodes/k.pbtxt --attr value=2.5
expect "$("$EMPIRIC" node run nodes/k.pbtxt)" "2.5" "a node of empiric ch"
expect_ok "$EMPIRIC" rm nodes/k.pbtxt
[ -e nodes/k.pbtxt ] && fail "empiric rm left nodes/k.pbtxt"
# ch was set: the name is gone, at the root and in node.
expect_error "not expected: set" "$EMPIRIC" set nodes/k.pbtxt --attr value=3
expect_error "not expected: set" "$EMPIRIC" node set nodes/k.pbtxt --attr value=3
true
