# Building tfvfs, in a container or without Docker. It needs libfuse3 and its
# headers: libfuse3-dev on Debian, fuse3-devel on Fedora. Linux only.
# The compiler flags are in compile_flags.txt, which clangd reads too.
# Other tasks are in tool/.

CC ?= cc
CFLAGS ?= -O1 -g
CFLAGS += $(shell cat compile_flags.txt)
LDLIBS += $(shell pkg-config --libs fuse3)
PREFIX ?= /usr/local

.DEFAULT_GOAL := help

##@ Build

.PHONY: build
build: tfvfs ## Build ./tfvfs

tfvfs: tfvfs.c compile_flags.txt
	$(CC) $(CFLAGS) $(LDFLAGS) -o $@ $< $(LDLIBS)

.PHONY: install
install: tfvfs ## Copy it to PREFIX/bin
	install -D tfvfs $(DESTDIR)$(PREFIX)/bin/tfvfs

.PHONY: clean
clean: ## Remove ./tfvfs
	rm -f tfvfs

##@ Stuff

.PHONY: help
help: ## Show this help
	@awk 'BEGIN {FS = ":.*##"; printf "\nUsage:\n  make \033[36m<target>\033[0m\n"} /^[a-zA-Z_0-9-]+:.*?##/ { printf "  \033[36m%-14s\033[0m %s\n", $$1, $$2 } /^##@/ { printf "\n\033[1m%s\033[0m\n", substr($$0, 5) } ' $(MAKEFILE_LIST)
