# A value of --input may be a vector or a matrix, with commas or spaces.
. "$(dirname "$0")/lib/lib.sh"
start
expect "$("$EMPIRIC" node run "$VFS/nodes/y.pbtxt" --input x=1,2,3 2>/dev/null)" "[2 4 6]" "a vector"
expect "$("$EMPIRIC" node run "$VFS/nodes/y.pbtxt" --input 'x=[[1 2] [3 4]]' 2>/dev/null)" "[[2 4]
 [6 8]]" "a matrix"
expect "$(echo '[5,6]' | "$EMPIRIC" node run "$VFS/nodes/y.pbtxt" --input x=@- 2>/dev/null)" "[10 12]" "stdin"
