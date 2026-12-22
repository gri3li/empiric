# empiric tensor diff compares two files of tensors a column at a time, as
# numpy.isclose: the columns that differ, with the greatest difference, where
# it is, the mean, the greatest relative one, how many differ and how many
# are NaN in one file only. It exits as cmp: 0 close, 1 differ, 2 trouble. A
# .npy and a .pb of one tensor are close.
. "$(dirname "$0")/lib/lib.sh"
start
cd "$VFS"
run() {
    expect_ok "$EMPIRIC" node run nodes/y.pbtxt --input "x=$1" --output "y=@$WORK/$2"
}
run '[[1 2] [3 4]]' a.npy
run '[[1 2] [3 4]]' a.pb
run '[[1 2] [3 4.5]]' b.npy
run '[[nan 2] [3 4]]' n.npy
run '[1 2]' v.npy
cd "$WORK"
# diff <args>: its output, and its exit code in $code.
diff() {
    code=0
    out=$("$EMPIRIC" tensor diff "$@" 2>&1) || code=$?
}

diff a.npy a.pb
expect "$code" 0 "a .npy and a .pb of one tensor: $out"
expect "$(echo "$out" | sed -n 1,3p)" "$(printf '%s\n' 'shape   [2 2]' 'type    float' \
    'differ  0 of 2 columns, 0 of 4 values; atol 1e-08, rtol 1e-05')" "the head of close tensors"

diff a.npy b.npy
expect "$code" 1 "tensors that differ: $out"
expect "$(echo "$out" | sed -n 3p)" "differ  1 of 2 columns, 1 of 4 values; atol 1e-08, rtol 1e-05" \
    "what differs"
expect "$(echo "$out" | sed -n 5,6p)" "$(printf '%s\n' 'column  max  at  mean  rel    differ  nan' \
    '1       1    1   0.5   0.111  1       0')" "the column that differs"
diff --all --field column,differ a.npy b.npy
expect "$out" "$(printf '0\t0\n1\t1')" "--all and --field"
diff --atol 1 a.npy b.npy
expect "$code" 0 "--atol 1: $out"

diff --field column,max,differ,nan n.npy a.npy
expect "$code" 1 "a NaN in one file"
expect "$out" "$(printf '0\t0\t1\t1')" "the NaN counts, and no difference of numbers"

diff a.npy v.npy
expect "$code" 2 "shapes that differ"
expect "$out" "empiric error: the shapes differ: [2 2] and [2]" "the error of shapes"
diff a.npy nope.npy
expect "$code" 2 "a file that is not there"
cd /
