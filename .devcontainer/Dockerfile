# The base is an image that was already on this machine: any Debian 12 will
# do, such as debian:bookworm-slim.
FROM python:3.12-slim

RUN apt-get update \
    && apt-get install -y --no-install-recommends \
        build-essential cmake ninja-build gdb clang-format git openssh-client \
        pkg-config fuse3 libfuse3-dev \
    && rm -rf /var/lib/apt/lists/*
