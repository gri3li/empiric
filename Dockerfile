# Builds and runs tfvfs, with TensorFlow and TensorBoard. tool/shell.sh builds
# it as tfvfs-base and gives a container what it needs at run time.

# The Debian release is named, so that the tag does not move to the next one.
FROM python:3.14-trixie

ENV PIP_NO_CACHE_DIR=1 \
    PIP_DISABLE_PIP_VERSION_CHECK=1

COPY requirements.system /tmp/requirements.system
RUN apt-get update \
    && xargs -a /tmp/requirements.system apt-get install -y --no-install-recommends \
    && rm -rf /tmp/requirements.system /var/lib/apt/lists/*

COPY requirements.txt /tmp/requirements.txt
RUN pip install -r /tmp/requirements.txt && rm /tmp/requirements.txt
