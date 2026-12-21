#!/bin/sh
# usage: scripts/container.sh [command...]
#
# Open a shell in the container of the project, or run a command there. It
# builds the image first, empiric-base, the dev stage of the Dockerfile, from
# the cache of Docker when nothing changed. The container is named as its
# image: a second call goes into the running one and sees its mounts; the first
# call starts it, and the container goes away when that call ends. -h and
# --help as the first argument show this; to pass them to a command, name the
# command first.
#
# Run it on the host. A personal wrapper, in local/scripts/, sets these:
#   EMPIRIC_BUILD     a directory with a Dockerfile FROM empiric-base, built as
#                     EMPIRIC_IMAGE
#   EMPIRIC_IMAGE     the image to run: empiric-base by default
#   EMPIRIC_RUN_ARGS  more flags of docker run, split at spaces
set -eu
case "${1:-}" in -h | --help) awk 'NR > 1 { if (!/^#/) exit; sub(/^# ?/, ""); print }' "$0"; exit 0 ;; esac
cd "$(dirname "$0")/.."

image=${EMPIRIC_IMAGE:-empiric-base}

# build <tag> <dir> [flag...]: with the progress the first time, quietly
# after. Its variables are of the whole script, as sh has no local ones: they
# must not be `image`, the one to run.
build() {
    tag=$1 context=$2
    shift 2
    if docker image inspect "$tag" >/dev/null 2>&1; then
        docker build -q -t "$tag" "$@" "$context" >/dev/null
    else
        docker build -t "$tag" "$@" "$context"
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

build empiric-base . --target dev
if [ -n "${EMPIRIC_BUILD:-}" ]; then
    build "$image" "$EMPIRIC_BUILD"
fi
# FUSE needs the device and the right to mount, which weakens the isolation of
# the container: run only your own code in it. The project goes to /workspace,
# the WORKDIR of the image, whose PATH has /workspace/build/bin.
# --init: empiricd and TensorBoard run in the background, so their parent ends
# first and PID 1 gets them; an init reaps them as soon as they end, where a
# shell as PID 1 would leave them zombies for a while.
# shellcheck disable=SC2086 # EMPIRIC_RUN_ARGS is split on purpose
exec docker run --rm -i $tty --init --name "$image" \
    --device /dev/fuse --cap-add SYS_ADMIN \
    -v "$PWD:/workspace" \
    ${EMPIRIC_RUN_ARGS:-} \
    "$image" "$@"
