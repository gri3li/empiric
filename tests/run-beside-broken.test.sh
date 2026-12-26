# A run takes only what its node needs, with the attributes that the inputs tell
# filled in: broken nodes and functions beside it do not stop it, nor --debug.
. "$(dirname "$0")/lib/lib.sh"
start tests/data/broken.pbtxt
cd "$VFS"
expect "$("$EMPIRIC" node run nodes/y.pbtxt --input x=3)" "6" "y"
expect "$("$EMPIRIC" node run nodes/z.pbtxt --input x=3)" "36" "z, by a function that calls another"
expect "$("$EMPIRIC" node run nodes/w.pbtxt --input x=3)" "2" "w, with a value given that it does not need"
expect "$("$EMPIRIC" node run nodes/w.pbtxt --output y --input x=3)" "w:0 = 2
y:0 = 6" "w and y"
expect "$("$EMPIRIC" node run nodes/z.pbtxt --input x=3 --debug)" "36" "z with --debug"
