FROM python:3.14-trixie

# CLI11 2.5 or newer, for the layout of --help (src/lib/cli11/formatter.h):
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

COPY requirements.txt /tmp/requirements.txt
RUN pip install --no-cache-dir --disable-pip-version-check --requirement /tmp/requirements.txt \
    && rm /tmp/requirements.txt
