# With --color, node show and op show have their labels, of fields and of
# parts, as they are, and their values bright blue, - faint; the op of op
# show bold, its title; no kernel bold red. The trees of node show keep their
# own colors: branches and marks faint, files blue, ops magenta, types cyan.
# The signature of op show: the names of the arguments labels, their types
# values, ( , ) and -> faint.
# Cut the colors and the text is the same; --field and op show --raw are data:
# never painted.
. "$(dirname "$0")/lib/lib.sh"
start
cd "$VFS"
esc=$(printf '\033')
# p <code> <text>: <text> painted with the SGR <code>.
p() {
    printf '%s[%sm%s%s[0m' "$esc" "$1" "$2" "$esc"
}
cut_colors() {
    sed "s/$esc\[[0-9;]*m//g"
}
out=$("$EMPIRIC" node show --color nodes/y.pbtxt)
expect "$(echo "$out" | head -8)" "name    $(p 94 y)
op      $(p 94 Mul)
type    $(p 94 float)
shape   $(p 2 -)
device  $(p 2 -)
comment $(p 2 -)

inputs" "the labels as they are, the values blue, - faint"
expect "$(echo "$out" | sed -n 9p)" \
    "$(p 2 '├─ ')$(p 34 nodes/x.pbtxt)  $(p 35 Placeholder) $(p 36 float)" "a line of a tree"
expect "$(echo "$out" | cut_colors)" "$("$EMPIRIC" node show nodes/y.pbtxt)" "node show without the colors"
expect "$("$EMPIRIC" node show --color --inputs --input x nodes/y.pbtxt | sed -n 2p)" \
    "$(p 2 '├─ ')$(p 34 nodes/x.pbtxt)  $(p 35 Placeholder) $(p 36 float) $(p 2 '(fed)')" \
    "a mark faint"
expect_ok "$EMPIRIC" node ch nodes/w.pbtxt --comment 'w is' --comment 'the weight.'
expect "$("$EMPIRIC" node show --color nodes/w.pbtxt | sed -n 6,7p)" "comment $(p 94 'w is')
        $(p 94 'the weight.')" "a comment a value, a line at a time"
expect "$("$EMPIRIC" node show --color --field name,op nodes/y.pbtxt)" "y	Mul" "-o: no colors"
out=$("$EMPIRIC" op show --color AddN)
expect "$(echo "$out" | head -1)" "$(p 1 AddN)$(p 2 '(')inputs: $(p 94 'N * T')$(p 2 ')') $(p 2 '->') sum: $(p 94 T)" \
    "the op bold, the names of the arguments as they are, their types values, ( ) -> faint"
expect "$("$EMPIRIC" op show --color DecodeCSV | head -1)" \
    "$(p 1 DecodeCSV)$(p 2 '(')records: $(p 94 string)$(p 2 ,) record_defaults: $(p 94 OUT_TYPE)$(p 2 ')') $(p 2 '->') output: $(p 94 OUT_TYPE)" \
    "a comma faint"
echo "$out" | grep -Fqx "kernels $(p 94 'CPU, DEFAULT')" || fail "no kernels a value: $out"
echo "$out" | grep -Fqx "attrs" || fail "no heading attrs as it is: $out"
echo "$out" | grep -Fqx "  N $(p 94 'int, >= 1')" || fail "no attribute a value: $out"
echo "$out" | grep -Fqx "example" || fail "no heading example as it is: $out"
echo "$out" | grep -Fqx "  empiric node mk nodes/addn.pbtxt AddN --input inputs --input ..." ||
    fail "the example painted: $out"
expect "$(echo "$out" | cut_colors)" "$("$EMPIRIC" op show AddN)" "op show without the colors"
"$EMPIRIC" op show --color PyFunc |
    grep -Fqx "kernels $(p '1;31' 'none: a server of empiricd does not run it')" ||
    fail "no kernels red of PyFunc"
case $("$EMPIRIC" op show --color --raw AddN) in
*"$esc"*) fail "--raw painted" ;;
esac
