# Every script of tools/ prints its usage with --help and -h, starting with a
# "usage: tools/<name>" line, and is named in the table of tools/README.md;
# every script of that table exists. Neither runs anything else, so this is
# safe for shell.sh too, which has no docker in the container.
. "$(dirname "$0")/lib/lib.sh"
TOOLS=$ROOT/tools
for script in "$TOOLS"/*.sh; do
    name=$(basename "$script")
    for flag in --help -h; do
        help=$(sh "$script" "$flag") || fail "$name $flag: exit $?"
        case $(printf '%s\n' "$help" | head -n 1) in
        "usage: tools/$name"*) ;;
        *) fail "$name $flag: no \"usage: tools/$name\" line first" ;;
        esac
    done
    grep -qF "| \`$name\` |" "$TOOLS/README.md" || fail "$name is not in tools/README.md"
done
for name in $(grep -oE '^\| `[a-z-]+\.sh`' "$TOOLS/README.md" | tr -d '|` '); do
    [ -f "$TOOLS/$name" ] || fail "tools/README.md names $name, which does not exist"
done
