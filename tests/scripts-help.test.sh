# Every script of scripts/ prints its usage with --help and -h, starting with a
# "usage: scripts/<name>" line, and a target of the Makefile runs it. --help
# runs nothing else.
. "$(dirname "$0")/lib/lib.sh"
SCRIPTS=$ROOT/scripts
for script in "$SCRIPTS"/*.sh; do
    name=$(basename "$script")
    for flag in --help -h; do
        help=$(sh "$script" "$flag") || fail "$name $flag: exit $?"
        case $(printf '%s\n' "$help" | head -n 1) in
        "usage: scripts/$name"*) ;;
        *) fail "$name $flag: no \"usage: scripts/$name\" line first" ;;
        esac
    done
    grep -qE "^	.*scripts/$name( |\$)" "$ROOT/Makefile" || fail "no target of the Makefile runs $name"
done
