#!/bin/sh
# usage: scripts/image.sh [--jobs <n>] [--version <version>] [--push]
#
# Build the image to publish, for the platform of this Docker, and run the tests of
# tests/ on the commands in it. The image is ghcr.io/gri3li/empiric:<version>-<arch>,
# with the version dev by default. Its base, of Dockerfile.base, has a name of
# its content: it is taken from Docker or the registry, and built only if there is
# none, so that the versions of empiric share it.
#
#   -j, --jobs <n>   how many compilers, then tests, at once: 4 by default
#   --version <version>
#                    the version of the commands and the tag of the image, such as
#                    0.1.0: that of the git tag, for a release
#   --push           push the base, if it is new, and the image after the tests;
#                    for the workflow of a release, after docker login; needs
#                    --version
#
# Runs outside of the container of development: it needs Docker.
set -eu
case "${1:-}" in -h | --help) awk 'NR > 1 { if (!/^#/) exit; sub(/^# ?/, ""); print }' "$0"; exit 0 ;; esac
cd "$(dirname "$0")/.."

jobs=4
version=dev
push=
while [ $# -gt 0 ]; do
    case $1 in
    -j | --jobs)
        [ $# -ge 2 ] || { echo "$0: $1 takes a number" >&2; exit 2; }
        jobs=$2
        shift
        ;;
    --jobs=*) jobs=${1#--jobs=} ;;
    --version)
        [ $# -ge 2 ] || { echo "$0: $1 takes a version" >&2; exit 2; }
        version=$2
        shift
        ;;
    --version=*) version=${1#--version=} ;;
    --push) push=1 ;;
    *) echo "$0: unknown argument $1" >&2; exit 2 ;;
    esac
    shift
done
case $jobs in '' | *[!0-9]* | 0) echo "$0: --jobs $jobs: not a number of jobs" >&2; exit 2 ;; esac
# As a tag of Docker has it.
case $version in '' | [!0-9a-zA-Z]* | *[!0-9a-zA-Z.-]*) echo "$0: --version $version: not a version" >&2; exit 2 ;; esac
[ -z "$push" ] || [ "$version" != dev ] || { echo "$0: --push needs --version" >&2; exit 2; }
command -v docker >/dev/null || { echo "$0: no docker: run it outside of the container" >&2; exit 2; }

# EMPIRIC_REGISTRY is another place for a trial, such as localhost:5000.
registry=${EMPIRIC_REGISTRY:-ghcr.io/gri3li}
arch=$(docker version --format '{{.Server.Arch}}')
tensorflow=$(sed -n 's/^tensorflow==\([^; ]*\).*/\1/p' requirements.txt)
content=$(cat Dockerfile.base requirements.txt | shasum -a 256 | cut -c 1-12)
base=$registry/empiric-base:$content-$arch
image=$registry/empiric:$version-$arch

new_base=
if ! docker image inspect "$base" >/dev/null 2>&1 && ! error=$(docker pull --quiet "$base" 2>&1); then
    # Built only when the registry has none: after an error of the network, a new
    # one would take its name, and everyone would download it again.
    case $error in
    *unknown* | *"not found"* | *denied* | *unauthorized*) ;;
    *) echo "$0: $base: $error" >&2; exit 1 ;;
    esac
    docker build --file Dockerfile.base --tag "$base" .
    new_base=1
fi

# build <stage> <tag>
build() {
    docker build --target "$1" --tag "$2" --build-arg BASE="$base" --build-arg JOBS="$jobs" \
        --build-arg VERSION="$version" \
        --label org.opencontainers.image.source=https://github.com/gri3li/empiric \
        --label org.opencontainers.image.description="TensorFlow graphs as files" \
        --label org.opencontainers.image.licenses=MIT \
        --label org.opencontainers.image.version="$version" \
        --label io.github.gri3li.empiric.tensorflow="$tensorflow" .
}
build runtime "$image"
build test empiric-test

docker run --rm --init --device /dev/fuse --cap-add SYS_ADMIN --security-opt apparmor=unconfined \
    --volume "$PWD:/workspace:ro" --env EMPIRIC_VERSION="$version" empiric-test scripts/test.sh --jobs "$jobs"

if [ -n "$push" ]; then
    [ -z "$new_base" ] || docker push "$base"
    docker push "$image"
fi
echo "$image"
