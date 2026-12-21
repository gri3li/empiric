#!/bin/sh
# Install the dependencies without Docker, on Debian or Ubuntu.
# usage: tools/deps.sh [system|python]    both without an argument
set -eu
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
