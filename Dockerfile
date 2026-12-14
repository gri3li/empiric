FROM python:3.14-trixie

COPY requirements.system /tmp/requirements.system
RUN apt-get update && xargs -a /tmp/requirements.system apt-get install --yes --no-install-recommends \
    && rm -rf /tmp/requirements.system /var/lib/apt/lists/*

COPY requirements.txt /tmp/requirements.txt
RUN pip install --no-cache-dir --disable-pip-version-check --requirement /tmp/requirements.txt \
    && rm /tmp/requirements.txt
