# empiric node ch --comment replaces the comment of a node, an --comment a line of it, and
# keeps the rest; --rm-comment removes it. Both at once is an error, as is
# --rm-comment of a node with none.
. "$(dirname "$0")/lib/lib.sh"
start
cd "$VFS"
put nodes/q.pbtxt '# old
node { name: "q" op: "Identity" input: "y" }'
expect_ok "$EMPIRIC" node ch nodes/q.pbtxt --comment 'q is y.' --comment '' --comment '  Indented stays.'
expect "$(sed -n 3,5p nodes/q.pbtxt)" "$(printf '%s\n' '# q is y.' '#' '#   Indented stays.')" "the new comment of q"
grep -q '^# old$' nodes/q.pbtxt && fail "the old comment is left: $(cat nodes/q.pbtxt)"
expect "$("$EMPIRIC" node show --field op,comment nodes/q.pbtxt)" "$(printf 'Identity\tq is y.')" "the rest of q kept"
expect "$("$EMPIRIC" node ch --dry-run nodes/q.pbtxt --comment 'dry.' | sed -n 3p)" "# dry." "--dry-run"
expect "$(sed -n 3p nodes/q.pbtxt)" "# q is y." "--dry-run writes nothing"
expect_error "one or the other" "$EMPIRIC" node ch nodes/q.pbtxt --comment x --rm-comment
expect_ok "$EMPIRIC" node ch nodes/q.pbtxt --rm-comment
expect "$("$EMPIRIC" node show --field comment nodes/q.pbtxt)" "-" "no comment after --rm-comment"
expect_error "q has no comment" "$EMPIRIC" node ch nodes/q.pbtxt --rm-comment
