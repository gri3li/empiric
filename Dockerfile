# Two images: the stage dev, to work on empiric, and the stage runtime, to use it,
# which scripts/image.sh builds and .github/workflows/build.yml publishes. Name
# the stage, --target: the last one is only for tests.

# What runtime is FROM: an image of Dockerfile.base, by its exact name, which
# scripts/image.sh gives.
ARG BASE=empiric-base

# The stage dev: the image to build and work in, empiric-dev, which
# CONTRIBUTING.md runs with the project at /workspace. Images of local/ are
# FROM it.
FROM python:3.14-trixie AS dev

# CLI11 2.5 or newer, for the layout of --help (src/inner/cli11/formatter.h):
# trixie has 2.4.1, so libcli11-dev comes from forky, the next release. It is
# headers only, so it does not mix libraries of two releases. The pin keeps
# every other package on trixie. When trixie, or the base image, has CLI11
# 2.5, this goes.
RUN echo 'deb http://deb.debian.org/debian forky main' >/etc/apt/sources.list.d/forky.list \
    && printf '%s\n' \
        'Package: *' 'Pin: release n=forky' 'Pin-Priority: 100' '' \
        'Package: libcli11-dev' 'Pin: release n=forky' 'Pin-Priority: 990' \
        >/etc/apt/preferences.d/forky

COPY requirements.system /tmp/requirements.system
RUN apt-get update && xargs -a /tmp/requirements.system apt-get install --yes --no-install-recommends \
    && rm -rf /tmp/requirements.system /var/lib/apt/lists/*

COPY requirements.txt requirements-dev.txt /tmp/
RUN pip install --no-cache-dir --disable-pip-version-check --requirement /tmp/requirements-dev.txt \
    && rm /tmp/requirements.txt /tmp/requirements-dev.txt

# The project is mounted here, and what make builds runs by its name, as after
# make install: `empiric`, and the shebang of a node file,
# `env -S empiric node run`.
# Tests and scripts/ call build/bin/ by its path, so they run this build only.
WORKDIR /workspace
ENV PATH=/workspace/build/bin:$PATH
# No note on oneDNN from TensorFlow at each command: see Dockerfile.base.
ENV TF_CPP_MIN_LOG_LEVEL=1
# A shell by default, not the python3 of the base image. No init here: docker
# run --init gives one, and an ENTRYPOINT would get in the way of IDEs that run
# commands of their own in the container.
CMD ["bash"]

# The commands for runtime, as make install puts them, with no debug data: 2 MB
# in place of 130.
FROM dev AS build
COPY Makefile compile_flags.txt ./
COPY src/ src/
COPY tests/data/times_two.cc tests/data/
# A compiler takes up to 1 GB of memory.
ARG JOBS=4
ARG VERSION=dev
RUN make --jobs="$JOBS" VERSION="$VERSION" build build/times_two.so \
    && make VERSION="$VERSION" install DESTDIR=/out \
    && strip /out/usr/local/bin/*

# The image to publish: the commands on top of the base, so that a new version of
# empiric is a new layer of 2 MB and the rest stays as it was downloaded.
# No ENTRYPOINT: docker run <image> empiric ..., sh -c '...' and a shell all work.
FROM ${BASE} AS runtime
COPY docs/examples/ /usr/local/share/empiric/examples/
COPY --from=build /out/usr/local/bin/ /usr/local/bin/
WORKDIR /graphs
CMD ["bash"]

# runtime with what the tests of tests/ need, to run them on the commands of the
# image: scripts/image.sh does. The project is mounted at /workspace.
FROM runtime AS test
RUN apt-get update && apt-get install --yes --no-install-recommends curl procps \
    && rm -rf /var/lib/apt/lists/* \
    && mkdir /tested && ln -s /usr/local/bin /tested/bin
COPY --from=build /workspace/build/times_two.so /tested/
WORKDIR /workspace
# scripts/test.sh takes a path from the root of the project.
ENV EMPIRIC_BUILD=../tested
