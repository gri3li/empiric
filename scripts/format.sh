#!/bin/sh
# usage: scripts/format.sh [--check]
#
# Format the C++ sources of src/ with clang-format and .clang-format.
#
#   --check   only report: exit 1 if a file needs formatting
#
# Needs clang-format 21, of requirements-dev.txt, in PATH.
set -eu
case "${1:-}" in -h | --help) awk 'NR > 1 { if (!/^#/) exit; sub(/^# ?/, ""); print }' "$0"; exit 0 ;; esac
cd "$(dirname "$0")/.."

case "${1:-}" in
"") mode=-i ;;
--check) mode="--dry-run --Werror" ;;
*) echo "usage: scripts/format.sh [--check]" >&2; exit 2 ;;
esac
command -v clang-format >/dev/null || { echo "$0: no clang-format: pip install --requirement requirements-dev.txt" >&2; exit 1; }

# shellcheck disable=SC2086 # $mode is split on purpose
find src -name '*.cc' -o -name '*.h' | sort | xargs clang-format $mode
