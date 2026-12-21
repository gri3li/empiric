#!/bin/sh
# usage: scripts/compare-trees.sh [ref [graph...]]
#
# Compare the trees that the working copy and a commit mount from the same
# graphs: build both, mount each graph with both, diff the dumps of
# scripts/dump-tree.sh. Exits 1 when a tree differs.
#
#   ref     the commit: HEAD by default
#   graph   the graphs to mount: scripts/data/* by default
#
# Each build mounts its own copy of a graph, on ports 2481 and 2482. The build
# of a commit stays in build/compare/. Run it in the container or on Linux.
set -eu
case "${1:-}" in -h | --help) awk 'NR > 1 { if (!/^#/) exit; sub(/^# ?/, ""); print }' "$0"; exit 0 ;; esac

ref=${1:-HEAD}
[ $# -gt 0 ] && shift
# The paths of the graphs are from here, before the cd.
graphs=
for graph in "$@"; do
    graphs="$graphs $(realpath "$graph")"
done
cd "$(dirname "$0")/.."
[ -n "$graphs" ] || graphs=$(ls scripts/data/*.pbtxt scripts/data/*.pb 2>/dev/null || true)

commit=$(git rev-parse --verify "$ref^{commit}")
old=build/compare/$commit
# The daemon of the commit: tfvfsd before the project was named empiric.
daemon() {
    for name in empiricd tfvfsd; do
        [ -x "$old/build/bin/$name" ] && { echo "$old/build/bin/$name"; return; }
    done
}
if [ -z "$(daemon)" ]; then
    echo "building $ref ($commit) in $old"
    rm -rf "$old"
    mkdir -p "$old"
    git archive "$commit" | tar -x -C "$old"
    make -C "$old" build >/dev/null
    [ -n "$(daemon)" ] || { echo "$0: $ref has no empiricd" >&2; exit 2; }
fi
make build >/dev/null

work=$(mktemp -d)
pids=
cleanup() {
    for pid in $pids; do kill "$pid" 2>/dev/null || true; done
    wait
    rm -rf "$work"
}
trap cleanup EXIT

# start <empiricd> <graph> <dir> <port>: starts it and waits for the mount.
start() {
    mkdir -p "$3"
    # A commit before --listen had --port; one before source and target were
    # positional, the options --graph and --mountpoint too.
    help=$("$1" --help)
    case $help in
    *--listen*) "$1" "$2" "$3" --listen "127.0.0.1:$4" 2>"$3.log" & ;;
    *--graph*) "$1" --graph "$2" --mountpoint "$3" --port "$4" 2>"$3.log" & ;;
    *) "$1" "$2" "$3" --port "$4" 2>"$3.log" & ;;
    esac
    pid=$!
    pids="$pids $pid"
    while ! mountpoint -q "$3"; do
        kill -0 "$pid" 2>/dev/null || { cat "$3.log" >&2; exit 2; }
        sleep 0.05
    done
}

status=0
for graph in $graphs; do
    pids=
    # A graph is mounted once, so each build mounts a copy of its own, in a
    # directory of its own: the trees differ only by it and by the port, which
    # the dumps leave out. The copies keep the graph itself unchanged.
    for side in old new; do
        rm -rf "${work:?}/$side"
        mkdir -p "$work/$side"
        cp "$graph" "$work/$side/$(basename "$graph")"
    done
    start "$(daemon)" "$work/old/$(basename "$graph")" "$work/old/mnt" 2481
    start build/bin/empiricd "$work/new/$(basename "$graph")" "$work/new/mnt" 2482
    scripts/dump-tree.sh "$work/old/mnt" | sed -e "s#$work/old/#<work>/#g" -e "s#:2481\$#:<port>#" >"$work/old.txt"
    scripts/dump-tree.sh "$work/new/mnt" | sed -e "s#$work/new/#<work>/#g" -e "s#:2482\$#:<port>#" >"$work/new.txt"
    for pid in $pids; do kill "$pid"; wait "$pid"; done
    pids=
    if diff -u --label "$ref" --label "working copy" "$work/old.txt" "$work/new.txt"; then
        echo "same: $graph ($(wc -l <"$work/new.txt") lines)"
    else
        echo "differs: $graph"
        status=1
    fi
done
exit $status
