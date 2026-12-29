# .empiric/ops/tensorflow/ has a file for each op of TensorFlow, with the text of
# empiric op show; internal ops, such as _Send, are not there. All of it is
# read-only.
. "$(dirname "$0")/lib/lib.sh"
start
ops=$VFS/.empiric/ops
expect "$(names "$ops")" "tensorflow" "the libraries"
[ "$(ls "$ops/tensorflow" | wc -l)" -gt 1000 ] || fail "few ops: $(ls "$ops/tensorflow" | wc -l)"
ls -A "$ops/tensorflow" | grep '^[_.]' && fail "an internal op or .library"
expect "$(cat "$ops/tensorflow/MatMul")" "$("$EMPIRIC" op show MatMul)" "the file of MatMul"
expect "$(stat -c %s "$ops/tensorflow/MatMul")" "$("$EMPIRIC" op show MatMul | wc -c)" "its size"
# The ops that a server of empiricd runs.
expect "$(cd "$ops/tensorflow" && grep -lw '^kernels.*CPU' MatMul PyFunc)" "MatMul" "the ops with a kernel for CPU"
for path in none none/MatMul none/.library tensorflow/matmul tensorflow/_Send tensorflow/.library tensorflow/MatMul/x; do
    [ ! -e "$ops/$path" ] || fail "ops/$path is there"
done
rm "$ops/tensorflow/MatMul" 2>/dev/null && fail "rm of an op"
mv "$ops/tensorflow/MatMul" "$ops/tensorflow/M" 2>/dev/null && fail "mv of an op"
echo x 2>/dev/null >"$ops/tensorflow/MatMul" && fail "a write to an op"
mkdir "$ops/mine" 2>/dev/null && fail "mkdir in ops/"
[ -s "$ops/tensorflow/MatMul" ] || fail "MatMul is gone"
