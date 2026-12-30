#!/bin/sh
# usage: scripts/changes.sh [<tag>]
#
# Print what changed in a release, in Markdown, from the summaries of its commits:
# those of feat and fix, and first of all those with "!", which break something.
# The other types are not of interest to who uses empiric. The workflow of a release
# puts it into its notes.
#
#   tag   the tag of the release: its commits since the release before it. By
#         default the commits since the last release, which the next one will have
#
# A trial, such as v0.2.0-rc1, is a release before only for another trial: v0.2.0 has
# all since v0.1.0. The first release has no list. Needs git with the whole history
# and its tags.
set -eu
case "${1:-}" in -h | --help) awk 'NR > 1 { if (!/^#/) exit; sub(/^# ?/, ""); print }' "$0"; exit 0 ;; esac
cd "$(dirname "$0")/.."

[ $# -le 1 ] || { echo "$0: one tag at most" >&2; exit 2; }
case "${1:-}" in -*) echo "$0: unknown argument $1" >&2; exit 2 ;; esac
command -v git >/dev/null || { echo "$0: no git" >&2; exit 2; }

if [ $# -eq 1 ]; then
    git rev-parse --quiet --verify "refs/tags/$1^{commit}" >/dev/null || { echo "$0: no tag $1" >&2; exit 2; }
    to=$1
    from=$to^
else
    to=HEAD
    from=HEAD
fi
trials='*-*'
case $to in *-*) trials= ;; esac
before=$(git describe --tags --abbrev=0 --match 'v[0-9]*' --exclude "$trials" "$from" 2>/dev/null) || {
    echo "The first release."
    exit 0
}

# list <title> <pattern>: the summaries that match, without their type. What Markdown
# would take for its own, such as <dir>, is escaped, if the summary has no code.
list() {
    found=$(git log --no-merges --format=%s "$before..$to" | grep -E "$2" |
        sed -E -e 's/^[a-z]+(\([^)]*\))?!?: */- /' -e '/`/!s/[<*_]/\\&/g')
    [ -n "$found" ] || return 0
    printf '### %s\n\n%s\n\n' "$1" "$found"
}
list "Breaking changes" '^[a-z]+(\([^)]*\))?!:'
list Added '^feat(\([^)]*\))?:'
list Fixed '^fix(\([^)]*\))?:'
echo "[All the commits](https://github.com/gri3li/empiric/compare/$before...$to)"
