#!/bin/sh
# usage: scripts/lint.sh [--fix] [file.cc...]
#
# Check the C++ sources of src/ with clang-tidy and .clang-tidy. Exits 1 when
# there is a warning, or a file does not parse.
#
#   --fix     apply the fixes, one file at a time so that a header is fixed
#             once, then run scripts/format.sh
#   file.cc   the files to check: every src/**/*.cc by default
#
# clang-tidy reads the flags of compile_flags.txt, as clangd does. A warning in
# a header shows once, not once per file that includes it. Needs clang-tidy 21,
# of requirements-dev.txt, in PATH, and the headers of TensorFlow at
# build/tensorflow, as make build or make lint links them.
set -eu
case "${1:-}" in -h | --help) awk 'NR > 1 { if (!/^#/) exit; sub(/^# ?/, ""); print }' "$0"; exit 0 ;; esac
cd "$(dirname "$0")/.."

fix=
if [ "${1:-}" = --fix ]; then
    fix=--fix
    shift
fi
case "${1:-}" in
-*) echo "usage: scripts/lint.sh [--fix] [file.cc...]" >&2; exit 2 ;;
esac
command -v clang-tidy >/dev/null || { echo "$0: no clang-tidy: pip install --requirement requirements-dev.txt" >&2; exit 1; }
[ $# -gt 0 ] || set -- $(find src -name '*.cc' | sort)

# The headers of TensorFlow: build/tensorflow, which compile_flags.txt names.
[ -e build/tensorflow ] || { echo "$0: no build/tensorflow: run make build first" >&2; exit 2; }

out=$(mktemp -d)
trap 'rm -rf "$out"' EXIT
if [ -n "$fix" ]; then
    for file in "$@"; do
        clang-tidy --quiet --fix "$file" >"$out/$(echo "$file" | tr / _).log" 2>&1 || true
    done
else
    printf '%s\n' "$@" | xargs -P "$(nproc)" -I{} sh -c \
        'clang-tidy --quiet "$1" >"$2/$(echo "$1" | tr / _).log" 2>&1 || true' _ {} "$out"
fi

if grep -h ' error:' "$out"/*.log >&2; then
    echo "$0: a file does not parse" >&2
    exit 1
fi
# Each warning with its two lines of context, once.
cat "$out"/*.log | awk '
    / warning:/ { show = !seen[$0]++; left = 3; if (show) found = 1 }
    left > 0 { if (show) print; left-- }
    END { exit found }
' && found=0 || found=1

if [ -n "$fix" ]; then
    scripts/format.sh
    echo "$0: fixes applied; build and test before committing" >&2
    exit 0
fi
exit "$found"
