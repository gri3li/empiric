# Every script of scripts/ prints its usage with --help and -h, starting with a
# "usage: scripts/<name>" line, and is named in the table of scripts/README.md;
# every script of that table exists. Neither runs anything else, so this is
# safe for container.sh too, which has no docker in the container.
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
    grep -qF "| \`$name\` |" "$SCRIPTS/README.md" || fail "$name is not in scripts/README.md"
done
for name in $(grep -oE '^\| `[a-z-]+\.sh`' "$SCRIPTS/README.md" | tr -d '|` '); do
    [ -f "$SCRIPTS/$name" ] || fail "scripts/README.md names $name, which does not exist"
done
