# The lines of # at the top of a node, after the shebang, are its comment: it
# reads back there, is right above the node in graph.pbtxt, survives a run and
# a restart, and a text with none drops it.
. "$(dirname "$0")/lib/lib.sh"
start
printf '%s\n' '#!/usr/bin/env -S empiric node run' '# y is x times w.' '#' '#   indented' \
    'op: "Mul"' '# lost: not at the top' 'input: "x" input: "w"' >"$WORK/y"
expect_ok cp "$WORK/y" "$VFS/nodes/y.pbtxt"
expect "$(sed -n 3,5p "$VFS/nodes/y.pbtxt")" "$(printf '%s\n' '# y is x times w.' '#' '#   indented')" "the comment of y"
expect "$(sed -n 6,7p "$VFS/nodes/y.pbtxt")" "$(printf '%s\n' 'node {' '  name: "y"')" "the node after its comment"
grep -q '_comment\|lost' "$VFS/nodes/y.pbtxt" && fail "y shows more than its comment: $(cat "$VFS/nodes/y.pbtxt")"
expect "$(grep -A1 '^# y is x times w.' "$VFS/graph.pbtxt" | tail -1)" "#" "the comment of y in graph.pbtxt"
expect "$("$EMPIRIC" node run "$VFS/nodes/y.pbtxt" --input x=3 2>/dev/null)" "6" "y with a comment"
stop
"$EMPIRICD" "$GRAPH" "$VFS" --listen "127.0.0.1:$PORT" >"$LOG" 2>&1 &
PID=$!
while ! mountpoint -q "$VFS"; do sleep 0.05; done
expect "$(sed -n 3p "$VFS/nodes/y.pbtxt")" "# y is x times w." "the comment of y after a restart"
expect_ok put "$VFS/nodes/y.pbtxt" 'op: "Mul" input: "x" input: "w"'
expect "$(sed -n 3p "$VFS/nodes/y.pbtxt")" 'node {' "y with its comment dropped"
