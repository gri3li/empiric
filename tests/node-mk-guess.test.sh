# empiric node mk notes a dtype of int32 guessed from a value, a trap in a
# graph of floats; a dtype given, or a float, gives no note.
. "$(dirname "$0")/lib/lib.sh"
start
cd "$VFS"
note=$("$EMPIRIC" node mk nodes/c.pbtxt Const --attr 'value=[1 2]' 2>&1 >/dev/null)
expect "$note" "empiric note: c is int32, guessed from the value
hint: --attr dtype=float makes it float" "the note"
expect "$("$EMPIRIC" node mk nodes/f.pbtxt Const --attr dtype=float --attr 'value=[1 2]' 2>&1)" "" "a dtype given"
expect "$("$EMPIRIC" node mk nodes/g.pbtxt Const --attr 'value=[1.5 2]' 2>&1)" "" "a float"
