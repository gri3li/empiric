# tfvfs needs libfuse3 and its headers: libfuse3-dev on Debian, fuse3-devel on
# Fedora. It builds on Linux only: macOS has no FUSE of its own.
#
# compile_flags.txt has the same flags for clangd.
#
# `make` lists the targets.

CC ?= cc
CFLAGS ?= -O1 -g
CFLAGS += -std=gnu11 -Wall -Wextra $(shell pkg-config --cflags fuse3)
LDLIBS += $(shell pkg-config --libs fuse3)
PREFIX ?= /usr/local

# The service of `make shell`; the local .env may name another one.
DEV ?= tfvfs
-include .env

# For `make deps`, outside a container.
VENV ?= .venv
SUDO ?= $(shell [ "$$(id -u)" = 0 ] || echo sudo)

.DEFAULT_GOAL := help

##@ Dependencies (without Docker, Debian or Ubuntu)

.PHONY: deps
deps: deps-system deps-python ## Install everything

# python3-venv is not in requirements.system: the Docker image has its own Python.
.PHONY: deps-system
deps-system: ## Install the packages of requirements.system
	@command -v apt-get >/dev/null || { echo "$@ needs apt-get" >&2; exit 1; }
	$(SUDO) apt-get update
	$(SUDO) apt-get install -y --no-install-recommends python3-venv $$(cat requirements.system)

.PHONY: deps-python
deps-python: ## Install requirements.txt into $(VENV)
	python3 -m venv $(VENV)
	$(VENV)/bin/pip install -r requirements.txt

##@ Build

.PHONY: build
build: tfvfs ## Build ./tfvfs

tfvfs: tfvfs.c
	$(CC) $(CFLAGS) $(LDFLAGS) -o $@ $< $(LDLIBS)

.PHONY: install
install: tfvfs ## Copy it to $(PREFIX)/bin
	install -D tfvfs $(DESTDIR)$(PREFIX)/bin/tfvfs

.PHONY: clean
clean: ## Remove ./tfvfs
	rm -f tfvfs

##@ Container (on the host)

.PHONY: shell
shell: ## Open a shell in the container
	docker compose run --rm $(DEV)

##@ Stuff

.PHONY: help
help: ## Show this help
	@awk 'BEGIN {FS = ":.*##"; printf "\nUsage:\n  make \033[36m<target>\033[0m\n"} /^[a-zA-Z_0-9-]+:.*?##/ { printf "  \033[36m%-14s\033[0m %s\n", $$1, $$2 } /^##@/ { printf "\n\033[1m%s\033[0m\n", substr($$0, 5) } ' $(firstword $(MAKEFILE_LIST))
