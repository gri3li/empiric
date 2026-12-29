# --color says when empiric colors what it prints: auto, the default, on a
# terminal without NO_COLOR and TERM=dumb; always, as --color with no value;
# never. An error is red, line by line, but its hint:, cyan. The tests run
# empiric in a pipe, so auto colors nothing; script(1) gives it a terminal.
. "$(dirname "$0")/lib/lib.sh"
esc=$(printf '\033')
red="$esc[31mempiric error: no op matmul in TensorFlow$esc[0m
$esc[36mhint: did you mean MatMul?$esc[0m"
plain="empiric error: no op matmul in TensorFlow
hint: did you mean MatMul?"
# on <args>: the stderr of empiric op show matmul with <args>, in a pipe.
on() {
    "$EMPIRIC" "$@" op show matmul 2>&1 && fail "op show matmul: no error"
}
expect "$(on --color=always)" "$red" "--color=always"
expect "$(on --color)" "$red" "--color with no value"
expect "$("$EMPIRIC" op show matmul --color 2>&1)" "$red" "--color after the command"
expect "$(on --color=never)" "$plain" "--color=never"
expect "$(on)" "$plain" "auto in a pipe"
expect "$(on --color=auto)" "$plain" "--color=auto in a pipe"
expect "$(NO_COLOR=1 on --color=always)" "$red" "--color=always over NO_COLOR"
expect_error "--color: bad not in {auto,always,never}" "$EMPIRIC" --color=bad op show MatMul
# tty <env...>: the output of empiric op show matmul on a terminal, as script
# gives it: its lines end with \r.
tty() {
    env "$@" script -qec "$EMPIRIC op show matmul" /dev/null | tr -d '\r'
}
expect "$(tty TERM=xterm)" "$red" "auto on a terminal"
expect "$(tty TERM=xterm NO_COLOR=1)" "$plain" "auto with NO_COLOR"
expect "$(tty TERM=xterm NO_COLOR=)" "$red" "auto with an empty NO_COLOR"
expect "$(tty TERM=dumb)" "$plain" "auto with TERM=dumb"
