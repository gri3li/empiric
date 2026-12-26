# The helpers of the tests: each test sources it, mounts a graph of its own and
# checks one thing. Run the tests with scripts/test.sh.
#
# A test gets a work directory, $WORK, with a copy of its graph ($GRAPH), the
# mount point ($VFS) and the log of empiricd ($LOG); all of it goes at the end.
#
# Tests run at once, so a test uses only its own ports: $PORT, which start
# listens at, and $((PORT + 1)) to $((PORT + 9)) for more servers. Anything
# else the machine shows, such as the lines of mount ls, may be of another
# test: a test looks for its own, never at the whole.

set -eu
ROOT=$(cd "$(dirname "$0")/.." && pwd)
cd "$ROOT"
EMPIRICD=$ROOT/build/bin/empiricd
EMPIRIC=$ROOT/build/bin/empiric
PORT=${TEST_PORT:-2700}
WORK=$(mktemp -d)
VFS=$WORK/vfs
LOG=$WORK/empiricd.log
GRAPH=
PID=

cleanup() {
    if [ -n "$PID" ]; then
        kill "$PID" 2>/dev/null || true
        wait "$PID" 2>/dev/null || true
    fi
    if awk -v dir="$VFS" '$2 == dir { found = 1 } END { exit !found }' /proc/mounts; then
        fusermount3 -u "$VFS"
    fi
    case $WORK in
    /tmp/*) rm -rf "$WORK" ;;
    esac
}
trap cleanup EXIT

# alive <pid>: whether the process runs: a zombie, ended but not reaped yet,
# does not, though kill -0 still finds it.
alive() {
    [ -r "/proc/$1/stat" ] && ! awk '{ sub(/^.*\) /, ""); exit $1 != "Z" }' "/proc/$1/stat" 2>/dev/null
}

fail() {
    echo "FAIL: $*" >&2
    if [ -s "$LOG" ]; then
        echo "-- the log of empiricd:" >&2
        cat "$LOG" >&2
    fi
    exit 1
}

# build_op_library <file.so>: the library of custom ops of
# tests/data/times_two.cc, built as TensorFlow says to build one.
build_op_library() {
    flags=$(python3 -c 'import tensorflow as tf; print(*tf.sysconfig.get_compile_flags(), *tf.sysconfig.get_link_flags())' 2>"$WORK/flags.log") ||
        fail "build_op_library: $(tail -n 3 "$WORK/flags.log")"
    # shellcheck disable=SC2086 # the flags are split on purpose
    ${CXX:-c++} -std=c++17 -shared -fPIC -o "$1" tests/data/times_two.cc $flags >"$WORK/build.log" 2>&1 ||
        fail "build_op_library: $(cat "$WORK/build.log")"
}

# build_program <file> <source.cc>: a program of a test, with the classes of
# src/inner/, for what no command shows yet.
build_program() {
    tf=$(readlink -f build/tensorflow)
    # shellcheck disable=SC2046 # the flags are split on purpose
    ${CXX:-c++} $(cat compile_flags.txt) -o "$1" "$2" -xnone build/libempiric.a -L"$tf" \
        -l:libtensorflow_cc.so.2 -l:libtensorflow_framework.so.2 "-Wl,-rpath,$tf" \
        >"$WORK/build.log" 2>&1 || fail "build_program: $(cat "$WORK/build.log")"
}

# start [graph [option...]]: starts empiricd on a copy of the graph,
# tests/data/mul.pbtxt by default, with the options, such as -vv, and waits for
# the mount. It listens at 127.0.0.1:$PORT unless the options have
# --listen.
start() {
    source=${1:-tests/data/mul.pbtxt}
    [ $# -gt 0 ] && shift
    GRAPH=$WORK/graph.${source##*.}
    cp "$source" "$GRAPH"
    mkdir -p "$VFS"
    case " $* " in
    *" --listen "*) ;;
    *) set -- --listen "127.0.0.1:$PORT" "$@" ;;
    esac
    "$EMPIRICD" "$GRAPH" "$VFS" "$@" >"$LOG" 2>&1 &
    PID=$!
    while ! mountpoint -q "$VFS"; do
        kill -0 "$PID" 2>/dev/null || fail "empiricd did not start"
        sleep 0.05
    done
}

# stop: stops empiricd with SIGTERM and gives its exit code.
stop() {
    kill "$PID"
    code=0
    wait "$PID" || code=$?
    PID=
    return "$code"
}

# put <file> <text>: writes a file as cp does, which tells of an error of
# close(), unlike a redirection of the shell.
put() {
    printf '%s\n' "$2" >"$WORK/put"
    cp "$WORK/put" "$1"
}

# expect <actual> <expected> <what>
expect() {
    [ "$1" = "$2" ] || fail "$3: '$1', expected '$2'"
}

# expect_ok <command...>: the command goes well.
expect_ok() {
    out=$("$@" 2>&1) || fail "$*: $out"
}

# expect_error <text> <command...>: the command fails, and says <text>.
expect_error() {
    text=$1
    shift
    if out=$("$@" 2>&1); then
        fail "$*: no error, expected '$text'"
    fi
    case $out in
    *"$text"*) ;;
    *) fail "$*: '$out', expected '$text'" ;;
    esac
}

# expect_note <text> <command...>: the command goes well, and says <text>.
expect_note() {
    text=$1
    shift
    out=$("$@" 2>&1) || fail "$*: $out"
    case $out in
    *"empiric note: $text"*) ;;
    *) fail "$*: '$out', expected a note '$text'" ;;
    esac
}

# expect_log <text>: empiricd has logged <text>.
expect_log() {
    grep -qF -- "$1" "$LOG" || fail "the log has no '$1'"
}

# untimed <text>: <text> without the time and the pid that start each message
# of empiricd: "ERROR   EMPIRICD   ...".
untimed() {
    printf '%s\n' "$1" | sed 's/^[0-9]\{4\}-[0-9]\{2\}-[0-9]\{2\} [0-9]\{2\}:[0-9]\{2\}:[0-9]\{2\}\.[0-9]\{3\} \[[0-9]*\] *//'
}

# names <dir>: the names in a directory, hidden ones too, on one line.
names() {
    ls -A "$1" | tr '\n' ' ' | sed 's/ $//'
}

# field <file> <field>: the value of a field of a node, such as op: Mul. The
# fields of a node are indented in its block, `node {`.
field() {
    sed -n "s/^  $2: \"\\(.*\\)\"\$/\\1/p" "$1" | tr '\n' ' ' | sed 's/ $//'
}

# on_server <node...>: runs the nodes of the graph of the mount on its server,
# as a client of TensorFlow does, such as to set a variable.
on_server() {
    python3 - "$VFS/graph.pbtxt" "$PORT" "$@" >"$WORK/on_server.log" 2>&1 <<'PY' ||
import sys

import tensorflow as tf
from google.protobuf import text_format

tf.compat.v1.disable_eager_execution()
graph = tf.compat.v1.GraphDef()
with open(sys.argv[1]) as file:
    text_format.Parse(file.read(), graph)
tf.compat.v1.import_graph_def(graph, name="")
with tf.compat.v1.Session("grpc://localhost:" + sys.argv[2]) as session:
    session.run(sys.argv[3:])
PY
        fail "on_server $*: $(tail -n 3 "$WORK/on_server.log")"
}

# wait_marks <n> <pid> <file>: waits until <n> runs of w of
# tests/data/queue.pbtxt have their step on the server, waiting for q; <pid> is
# the last run, <file> its output.
wait_marks() {
    tries=0
    until [ "$("$EMPIRIC" node run "$VFS/nodes/marks.pbtxt" 2>/dev/null)" = "$1" ]; do
        kill -0 "$2" 2>/dev/null || fail "the run of w ended: $(cat "$3")"
        tries=$((tries + 1))
        [ $tries -lt 100 ] || fail "the step of w did not start"
        sleep 0.1
    done
}

# listening <port>: the local addresses that listen on the port, one per line,
# as /proc/net/tcp and tcp6 write them: in hex, each word of 32 bits in the
# order of the host, so ::ffff:127.0.0.1 is 0000000000000000FFFF00000100007F.
listening() {
    hex=$(printf '%04X' "$1")
    cat /proc/net/tcp /proc/net/tcp6 | awk -v port="$hex" '$4 == "0A" { split($2, a, ":"); if (a[2] == port) print a[1] }'
}
