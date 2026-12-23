# Building the commands of src/cmd/ with the classes of src/inner/ and the
# modules of src/lib/, in C++, and the tasks around it: install, test, format,
# lint, check. Linux only: empiricd needs libfuse3 and its headers, and both
# commands need TensorFlow; see docs/install.md. The compiler flags are in
# compile_flags.txt, which clangd reads too. make alone lists the targets.

CXXFLAGS ?= -O1 -g
CXXFLAGS += $(shell cat compile_flags.txt)
# WERROR=1 turns warnings into errors, as make check does.
CXXFLAGS += $(if $(WERROR),-Werror)
PREFIX ?= /usr/local

# TensorFlow comes from its Python package: build/tensorflow links to it, for
# the headers (compile_flags.txt names them) and the libraries. PYTHON is the
# Python of the package: the one of .venv/ if there is one, as docs/install.md
# makes it, python3 otherwise, as in the image of the Dockerfile.
PYTHON ?= $(if $(wildcard .venv/bin/python3),.venv/bin/python3,python3)
TF := build/tensorflow

# A command per directory of src/cmd/ with a main.cc. The shared code goes into one
# static library, so a command gets only what it uses.
# Only these are built, a .cc file deeper down is not: src/inner/<package>/*.cc and
# src/lib/<module>/*.cc into the library, src/cmd/<command>/*.cc,
# src/cmd/<command>/handlers/<group>/inner/*.cc and
# src/cmd/<command>/inner/<package>/*.cc into the command.
CMDS := $(patsubst src/cmd/%/main.cc,%,$(wildcard src/cmd/*/main.cc))
BINS := $(CMDS:%=build/bin/%)
LIB := build/libempiric.a
obj = $(patsubst src/%.cc,build/obj/%.o,$(1))
LIB_OBJ := $(call obj,$(wildcard src/inner/*/*.cc src/lib/*/*.cc))

.DEFAULT_GOAL := help

##@ Build

.PHONY: build
build: $(BINS) ## Build the commands into build/bin/

build/obj/%.o: src/%.cc build/cxxflags | $(TF)
	@mkdir -p $(@D)
	$(CXX) $(CXXFLAGS) -MMD -MP -c -o $@ $<

# The flags an object was built with: a change, such as WERROR=1 or another
# CXXFLAGS, rebuilds every object. The file changes only when they do.
build/cxxflags: FORCE
	@mkdir -p $(@D)
	@echo '$(CXXFLAGS)' | cmp -s - $@ || echo '$(CXXFLAGS)' >$@

.PHONY: FORCE
FORCE:

$(TF):
	@mkdir -p $(@D)
	@# A Python without the package is an error, not a link to nothing.
	dir=$$($(PYTHON) -c 'import importlib.util; print(importlib.util.find_spec("tensorflow").submodule_search_locations[0])') \
		&& [ -d "$$dir" ] || { echo "make: no tensorflow in $(PYTHON): give PYTHON=, the Python that has it" >&2; exit 1; }; \
		ln -sfn "$$dir" $@

# The version of empiric, for -V: in the file VERSION for now, until CI/CD
# gives it. Only lib/version gets it, so a new one rebuilds only that file.
VERSION := $(shell cat VERSION)
build/obj/inner/version/formatter.o: CXXFLAGS += -DEMPIRIC_VERSION='"$(VERSION)"'
build/obj/inner/version/formatter.o: VERSION

$(LIB): $(LIB_OBJ)
	rm -f $@
	$(AR) rcs $@ $^

define command
build/bin/$(1): $(call obj,$(wildcard src/cmd/$(1)/*.cc src/cmd/$(1)/handlers/*/inner/*.cc src/cmd/$(1)/inner/*/*.cc)) $(LIB)
	@mkdir -p $$(@D)
	$$(CXX) $$(LDFLAGS) -o $$@ $$^ $$(LDLIBS)
endef
$(foreach c,$(CMDS),$(eval $(call command,$(c))))

# The libraries of TensorFlow, found at run time where build/tensorflow points.
TF_LIBS = -L$(TF) -l:libtensorflow_cc.so.2 -l:libtensorflow_framework.so.2 -Wl,-rpath,$$(readlink -f $(TF))
build/bin/empiric: LDLIBS += $(TF_LIBS)
build/bin/empiricd: LDLIBS += $(TF_LIBS) $(shell pkg-config --libs fuse3)
# Its own bind() goes before the one of libc, for libtensorflow too (listen_binder.h).
build/bin/empiricd: LDLIBS += -ldl -Wl,--export-dynamic-symbol=bind

# Rebuild after a change of a header.
-include $(wildcard build/obj/*/*.d build/obj/*/*/*.d build/obj/*/*/*/*.d build/obj/*/*/*/*/*.d build/obj/*/*/*/*/*/*.d)

.PHONY: install
install: $(BINS) ## Copy the commands to PREFIX/bin
	install -D -t $(DESTDIR)$(PREFIX)/bin $^

.PHONY: uninstall
uninstall: ## Remove the commands from PREFIX/bin
	rm -f $(CMDS:%=$(DESTDIR)$(PREFIX)/bin/%)

.PHONY: clean
clean: ## Remove what was built
	rm -rf build/obj build/bin build/cxxflags $(LIB) $(TF)

##@ Checks

.PHONY: test
test: build ## Run the tests on a new build
	scripts/test.sh

.PHONY: format
format: ## Format the code of src/
	scripts/format.sh

.PHONY: lint
lint: $(TF) ## Check the code of src/ with clang-tidy
	scripts/lint.sh

.PHONY: check
check: ## Check before a commit: a build without warnings, format, lint, tests
	$(MAKE) build WERROR=1
	scripts/format.sh --check
	scripts/lint.sh
	scripts/test.sh

##@ Help

.PHONY: help
help: ## Show this help
	@awk 'BEGIN {FS = ":.*##"; printf "\nUsage:\n  make \033[36m<target>\033[0m\n"} /^[a-zA-Z_0-9-]+:.*?##/ { printf "  \033[36m%-14s\033[0m %s\n", $$1, $$2 } /^##@/ { printf "\n\033[1m%s\033[0m\n", substr($$0, 5) } ' $(firstword $(MAKEFILE_LIST))
