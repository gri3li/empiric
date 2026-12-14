#!/bin/sh
# Open a shell in the container of the project, or run a command there. Run it
# on the host. It builds the image first, from the cache of Docker when nothing
# changed. The container is named as its image: a second call goes into the
# running one and sees its mounts; the first call starts it, and the container
# goes away when that call ends.
# usage: tool/shell.sh [command...]
#
# A personal wrapper, in local/tool/, sets these:
#   EMPIRIC_BUILD     a directory with a Dockerfile FROM empiric-base, built as
#                   EMPIRIC_IMAGE
#   EMPIRIC_IMAGE     the image to run: empiric-base by default
#   EMPIRIC_RUN_ARGS  more flags of docker run, split at spaces
set -eu
cd "$(dirname "$0")/.."

image=${EMPIRIC_IMAGE:-empiric-base}

# build <image> <dir>: with the progress the first time, quietly after.
build() {
    if docker image inspect "$1" >/dev/null 2>&1; then
        docker build -q -t "$1" "$2" >/dev/null
    else
        docker build -t "$1" "$2"
    fi
}

# A terminal only when there is one: a command can run from a script too.
tty=
[ -t 0 ] && [ -t 1 ] && tty=-t
# The shell of the image: $SHELL if it sets one, bash otherwise.
[ $# -gt 0 ] || set -- sh -c 'exec "${SHELL:-bash}"'

if [ -n "$(docker ps -q --filter "name=^${image}\$")" ]; then
    exec docker exec -i $tty "$image" "$@"
fi

build empiric-base .
if [ -n "${EMPIRIC_BUILD:-}" ]; then
    build "$image" "$EMPIRIC_BUILD"
fi
# FUSE needs the device and the right to mount, which weakens the isolation of
# the container: run only your own code in it.
# shellcheck disable=SC2086 # EMPIRIC_RUN_ARGS is split on purpose
exec docker run --rm -i $tty --name "$image" \
    --device /dev/fuse --cap-add SYS_ADMIN \
    -v "$PWD:/workspace" -w /workspace \
    ${EMPIRIC_RUN_ARGS:-} \
    "$image" "$@"
