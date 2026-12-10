# Builds and runs tfvfs, with TensorFlow and TensorBoard. compose.yaml has what
# a container of this image needs at run time.

# The Debian release is named, so that the tag does not move to the next one.
FROM python:3.14-trixie

ENV PIP_NO_CACHE_DIR=1 \
    PIP_DISABLE_PIP_VERSION_CHECK=1

RUN apt-get update \
    && apt-get install -y --no-install-recommends \
        build-essential pkg-config fuse3 libfuse3-dev \
    && rm -rf /var/lib/apt/lists/*

COPY requirements.txt /tmp/requirements.txt
RUN pip install -r /tmp/requirements.txt && rm /tmp/requirements.txt
