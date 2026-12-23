# The stage dev: the image to build and work in, empiric-dev, which
# CONTRIBUTING.md runs with the project at /workspace. Images of local/ are
# FROM it. An image to publish will be stages of its own after it, which put the
# commands into /usr/local/bin with make install; so build this one with
# --target dev.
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
# A shell by default, not the python3 of the base image. No init here: docker
# run --init gives one, and an ENTRYPOINT would get in the way of IDEs that run
# commands of their own in the container.
CMD ["bash"]
