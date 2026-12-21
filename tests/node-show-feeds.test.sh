# empiric node show --feeds gives the placeholders a run needs, through
# control inputs, without a PlaceholderWithDefault, nor what --input gives.
. "$(dirname "$0")/lib/lib.sh"
start
cd "$VFS"
expect "$("$EMPIRIC" node show --feeds nodes/w.pbtxt)" "feeds
-" "the feeds of w"
expect_ok "$EMPIRIC" node mk nodes/p.pbtxt Placeholder --attr dtype=int32 --attr 'shape=[? 3]'
expect_ok "$EMPIRIC" node mk nodes/d.pbtxt PlaceholderWithDefault --input w --attr dtype=float --attr 'shape=[]'
expect_ok "$EMPIRIC" node mk nodes/q.pbtxt AddN --input y --input d --input ^p
expect "$("$EMPIRIC" node show --feeds nodes/q.pbtxt)" "feeds
├─ nodes/x.pbtxt  Placeholder float
└─ nodes/p.pbtxt  Placeholder int32 [? 3]" "the feeds of q"
expect "$("$EMPIRIC" node show --feeds --field name,type,shape nodes/q.pbtxt nodes/y.pbtxt)" \
    "$(printf 'x\tfloat\t-\np\tint32\t[? 3]')" "the feeds of q and y, each once"
expect "$("$EMPIRIC" node show --feeds --field name --input x=3 nodes/q.pbtxt)" "p" "x given"
expect_error "--input nope: no node nope" "$EMPIRIC" node show nodes/y.pbtxt --input nope
