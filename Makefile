# Building the commands of src/cmd/ with the modules of src/lib/, in a container or without Docker. It needs libfuse3 and its
# headers: libfuse3-dev on Debian, fuse3-devel on Fedora. Linux only.
# The compiler flags are in compile_flags.txt, which clangd reads too.
# Other tasks are in tool/.

CC ?= cc
CFLAGS ?= -O1 -g
CFLAGS += $(shell cat compile_flags.txt)
PREFIX ?= /usr/local

# A command per directory of src/cmd/ with a main.c. The modules go into one static library,
# so a command gets only what it uses.
CMDS := $(patsubst src/cmd/%/main.c,%,$(wildcard src/cmd/*/main.c))
BINS := $(CMDS:%=build/bin/%)
LIB := build/libtf.a
obj = $(patsubst src/%.c,build/obj/%.o,$(1))
LIB_OBJ := $(call obj,$(wildcard src/lib/*/*.c))

.DEFAULT_GOAL := help

##@ Build

.PHONY: build
build: $(BINS) ## Build the commands into build/bin/

build/obj/%.o: src/%.c compile_flags.txt
	@mkdir -p $(@D)
	$(CC) $(CFLAGS) -MMD -MP -c -o $@ $<

$(LIB): $(LIB_OBJ)
	rm -f $@
	$(AR) rcs $@ $^

define command
build/bin/$(1): $(call obj,$(wildcard src/cmd/$(1)/*.c)) $(LIB)
	@mkdir -p $$(@D)
	$$(CC) $$(LDFLAGS) -o $$@ $$^ $$(LDLIBS)
endef
$(foreach c,$(CMDS),$(eval $(call command,$(c))))

# Libraries of one command only.
build/bin/tfvfs: LDLIBS += $(shell pkg-config --libs fuse3)

# Rebuild after a change of a header.
-include $(wildcard build/obj/*/*/*.d)

.PHONY: install
install: $(BINS) ## Copy the commands to PREFIX/bin
	install -D -t $(DESTDIR)$(PREFIX)/bin $^

.PHONY: clean
clean: ## Remove what was built
	rm -rf build/obj build/bin $(LIB)

##@ Stuff

.PHONY: help
help: ## Show this help
	@awk 'BEGIN {FS = ":.*##"; printf "\nUsage:\n  make \033[36m<target>\033[0m\n"} /^[a-zA-Z_0-9-]+:.*?##/ { printf "  \033[36m%-14s\033[0m %s\n", $$1, $$2 } /^##@/ { printf "\n\033[1m%s\033[0m\n", substr($$0, 5) } ' $(firstword $(MAKEFILE_LIST))
