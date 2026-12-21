#!/bin/sh
# usage: scripts/install-deps.sh [system|python]
#
# Install the dependencies, without Docker, on Debian or Ubuntu.
#
#   system   the packages of requirements.system, with apt-get, through
#            sudo unless root
#   python   the packages of requirements.txt, in a virtual environment at
#            .venv/, or at $VENV
#   (none)   both
#
# CLI11 must be 2.5 or newer, which Debian trixie has only in forky: see how
# the Dockerfile takes it.
set -eu
case "${1:-}" in -h | --help) awk 'NR > 1 { if (!/^#/) exit; sub(/^# ?/, ""); print }' "$0"; exit 0 ;; esac
cd "$(dirname "$0")/.."

VENV=${VENV:-.venv}

system() {
	command -v apt-get >/dev/null || { echo "$0: needs apt-get" >&2; exit 1; }
	sudo=
	[ "$(id -u)" = 0 ] || sudo=sudo
	$sudo apt-get update
	# python3-venv is not in requirements.system: the Docker image has its own Python.
	$sudo apt-get install -y --no-install-recommends python3-venv $(cat requirements.system)
}

python() {
	python3 -m venv "$VENV"
	"$VENV/bin/pip" install -r requirements.txt
}

case "${1:-all}" in
	system) system ;;
	python) python ;;
	all) system; python ;;
	*) echo "usage: $0 [system|python]" >&2; exit 2 ;;
esac
