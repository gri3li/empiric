# Two stages: `base` builds and runs tfvfs, `clion-dev-container` adds what
# the work in CLion needs; `docker build --target base` leaves it out.

# --- base: build and run tfvfs ----------------------------------------------

# An image that was already on this machine: any Debian 12 will do, such as
# debian:bookworm-slim.
FROM python:3.12-slim AS base

RUN apt-get update \
    && apt-get install -y --no-install-recommends \
        build-essential cmake ninja-build pkg-config fuse3 libfuse3-dev \
    && rm -rf /var/lib/apt/lists/*

# --- clion-dev-container ----------------------------------------------------

FROM base AS clion-dev-container

# libicu-dev is for the IDE backend of CLion: parts of it are .NET.
RUN apt-get update \
    && apt-get install -y --no-install-recommends \
        libicu-dev gdb clang-format git openssh-client \
    && rm -rf /var/lib/apt/lists/*
