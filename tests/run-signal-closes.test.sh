# A run ended by SIGTERM, SIGINT or SIGHUP closes its session first: it dies of
# the signal, and the server does not keep its graph. Each graph holds 40 MB
# (big in tests/data/queue.pbtxt); SIGKILL would leave them all.
. "$(dirname "$0")/lib/lib.sh"
start tests/data/queue.pbtxt
rss() { echo $(($(ps -o rss= -p "$PID") / 1024)); }

# end <signal> <code>: runs w with m, which waits on the empty queue, and ends
# it with the signal once its step is on the server; the run dies of it, with the code of the shell.
runs=0
end() {
    python3 -c 'import os, signal, sys; signal.signal(signal.SIGINT, signal.SIG_DFL); os.execvp(sys.argv[1], sys.argv[1:])' \
        timeout 60 "$EMPIRIC" node run "$VFS/nodes/w.pbtxt" --output m --input x=0 >"$WORK/w.out" 2>&1 &
    W=$!
    runs=$((runs + 1))
    wait_marks $runs $W "$WORK/w.out"
    # timeout is the parent of the run: the signal goes to the run itself.
    kill -s "$1" "$(pgrep -P $W)"
    code=0
    wait $W || code=$?
    expect "$code" "$2" "the exit code for $1"
    [ -s "$WORK/w.out" ] && fail "the run said: $(cat "$WORK/w.out")"
    true
}

end TERM 143 # the first graph: the memory of the server grows once
before=$(rss)
end TERM 143
end INT 130
end HUP 129
after=$(rss)
[ $((after - before)) -lt 40 ] || fail "the server grew by $((after - before)) MB over 3 runs"
