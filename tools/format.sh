#!/bin/sh
# Formats the C++ sources of src/ with clang-format and .clang-format. Run it in
# the container, which has clang-format 21 of requirements.txt.
# usage: tools/format.sh [--check]    --check only reports: exit 1 if a file
#                                    needs formatting
set -eu
cd "$(dirname "$0")/.."

case "${1:-}" in
"") mode=-i ;;
--check) mode="--dry-run --Werror" ;;
*) echo "usage: tools/format.sh [--check]" >&2; exit 2 ;;
esac
command -v clang-format >/dev/null || { echo "$0: no clang-format: pip install -r requirements.txt" >&2; exit 1; }

# shellcheck disable=SC2086 # $mode is split on purpose
find src -name '*.cc' -o -name '*.h' | sort | xargs clang-format $mode
