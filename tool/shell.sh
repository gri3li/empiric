#!/bin/sh
# Open a shell in a container. Run it on the host.
# usage: tool/shell.sh [service]    tfvfs without an argument
set -eu
cd "$(dirname "$0")/.."

exec docker compose run --rm "${1:-tfvfs}"
