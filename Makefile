# Building the commands of src/cmd/ with the classes of src/inner/, in C++, and
# the tasks around it: install, test, format, lint, check. Linux only: empiricd needs libfuse3 and its headers, and both
# commands need TensorFlow; see docs/install.md. The compiler flags are in
# compile_flags.txt, which clangd reads too. make alone lists the targets.

CXXFLAGS ?= -O1 -g
CXXFLAGS += $(shell cat compile_flags.txt)
# WERROR=1 turns warnings into errors, as make check does. Its build is of its
# own, in build/werror/: in one place, each kind would rebuild all of the other.
CXXFLAGS += $(if $(WERROR),-Werror)
BUILD := $(if $(WERROR),build/werror,build)
# mold links a command in a second, the linker of binutils in ten; it is used if
# it is there.
LDFLAGS += $(if $(shell command -v mold),-fuse-ld=mold)
PREFIX ?= /usr/local

# TensorFlow comes from its Python package: build/tensorflow links to it, for
# the headers (compile_flags.txt names them) and the libraries. PYTHON is the
# Python of the package: the one of .venv/ if there is one, as docs/install.md
# makes it, python3 otherwise, as in the image of the Dockerfile.
PYTHON ?= $(if $(wildcard .venv/bin/python3),.venv/bin/python3,python3)
TF := build/tensorflow

# A command per directory of src/cmd/ with a main.cc. The shared code goes into one
# static library, so a command gets only what it uses.
# Only these are built, a .cc file deeper down is not: src/inner/<package>/*.cc
# into the library, src/cmd/<command>/*.cc,
# src/cmd/<command>/handlers/<group>/inner/*.cc and
# src/cmd/<command>/inner/<package>/*.cc into the command.
CMDS := $(patsubst src/cmd/%/main.cc,%,$(wildcard src/cmd/*/main.cc))
BINS := $(CMDS:%=$(BUILD)/bin/%)
LIB := $(BUILD)/libempiric.a
obj = $(patsubst src/%.cc,$(BUILD)/obj/%.o,$(1))
# The sources of a pattern without the unit tests, *_test.cc.
sources = $(filter-out %_test.cc,$(wildcard $(1)))
LIB_OBJ := $(call obj,$(call sources,src/inner/*/*.cc))

.DEFAULT_GOAL := help

##@ Build

.PHONY: build
build: $(BINS) ## Build the commands into build/bin/

# The headers of src/pch.h, compiled once: most of the time of a build is theirs.
# Of g++ only: clang has its own way. There is no $(BUILD)/pch.h, so one that
# the compiler cannot use is an error, not a slow build.
ifeq (,$(findstring clang,$(shell $(CXX) --version)))
PCH := $(BUILD)/pch.h.gch
endif

$(BUILD)/pch.h.gch: src/pch.h $(BUILD)/cxxflags | $(TF)
	$(CXX) $(patsubst -xc++,-xc++-header,$(CXXFLAGS)) -c -o $@ $<

$(BUILD)/obj/%.o: src/%.cc $(BUILD)/cxxflags $(PCH) | $(TF)
	@mkdir -p $(@D)
	$(CXX) $(CXXFLAGS) $(if $(PCH),-Winvalid-pch -include $(PCH:.gch=)) -MMD -MP -c -o $@ $<

# What an object was built with: the flags, the compiler and TensorFlow. A change,
# such as another CXXFLAGS, rebuilds every object. The file changes only when
# they do.
$(BUILD)/cxxflags: FORCE | $(TF)
	@mkdir -p $(@D)
	@{ echo '$(CXXFLAGS)'; $(CXX) --version | head -n 1; \
		cksum <$(TF)/include/tensorflow/core/public/release_version.h; } >$@.new
	@if cmp -s $@.new $@; then rm $@.new; else mv $@.new $@; fi

.PHONY: FORCE
FORCE:

$(TF):
	@mkdir -p $(@D)
	@# A Python without the package is an error, not a link to nothing.
	dir=$$($(PYTHON) -c 'import importlib.util; print(importlib.util.find_spec("tensorflow").submodule_search_locations[0])') \
		&& [ -d "$$dir" ] || { echo "make: no tensorflow in $(PYTHON): give PYTHON=, the Python that has it" >&2; exit 1; }; \
		ln -sfn "$$dir" $@

# The version of empiric, for -V: that of the git tag, which the workflow of a
# release gives, make VERSION=0.1.0; any other build is dev. Only inner/version
# gets it, so a new one rebuilds only that file.
VERSION = dev
$(BUILD)/obj/inner/version/formatter.o: CXXFLAGS += -DEMPIRIC_VERSION='"$(VERSION)"'
$(BUILD)/obj/inner/version/formatter.o: $(BUILD)/version

# As cxxflags: the file changes only when the version does.
$(BUILD)/version: FORCE
	@mkdir -p $(@D)
	@echo '$(VERSION)' >$@.new
	@if cmp -s $@.new $@; then rm $@.new; else mv $@.new $@; fi

# Thin: it has the names of the objects, not a copy of them.
$(LIB): $(LIB_OBJ)
	rm -f $@
	$(AR) rcsT $@ $^

define command
$(BUILD)/bin/$(1): $(call obj,$(call sources,src/cmd/$(1)/*.cc src/cmd/$(1)/handlers/*/inner/*.cc src/cmd/$(1)/inner/*/*.cc)) $(LIB)
	@mkdir -p $$(@D)
	$$(CXX) $$(LDFLAGS) -o $$@ $$^ $$(LDLIBS)
endef
$(foreach c,$(CMDS),$(eval $(call command,$(c))))

# The libraries of TensorFlow, found at run time where build/tensorflow points.
TF_LIBS = -L$(TF) -l:libtensorflow_cc.so.2 -l:libtensorflow_framework.so.2 -Wl,-rpath,$$(readlink -f $(TF))
$(BUILD)/bin/empiric: LDLIBS += $(TF_LIBS)
$(BUILD)/bin/empiricd: LDLIBS += $(TF_LIBS) $(shell pkg-config --libs fuse3)
# Its own bind() goes before the one of libc, for libtensorflow too (listen_binder.h).
$(BUILD)/bin/empiricd: LDLIBS += -ldl -Wl,--export-dynamic-symbol=bind

# The unit tests, *_test.cc beside the class they test, are one program, so that
# TensorFlow is linked and loaded once. It has the classes of both commands, and as
# empiricd their bind(), so that its server listens at the loopback only.
UNIT_OBJ := $(call obj,src/unit_main.cc $(shell find src -name '*_test.cc') \
	$(call sources,src/cmd/empiric/router.cc src/cmd/*/handlers/*/inner/*.cc src/cmd/*/inner/*/*.cc))

$(BUILD)/unit: $(UNIT_OBJ) $(LIB)
	$(CXX) $(LDFLAGS) -o $@ $^ $(LDLIBS)
$(BUILD)/unit: LDLIBS += $(TF_LIBS) $(shell pkg-config --libs fuse3) -ldl -Wl,--export-dynamic-symbol=bind

# The library of custom ops of the tests, as TensorFlow says to build one.
$(BUILD)/times_two.so: tests/data/times_two.cc $(BUILD)/cxxflags | $(TF)
	$(CXX) $(CXXFLAGS) $(LDFLAGS) -shared -fPIC -o $@ $< -L$(TF) -l:libtensorflow_framework.so.2

# Rebuild after a change of a header.
-include $(wildcard $(BUILD)/obj/*/*.d $(BUILD)/obj/*/*/*.d $(BUILD)/obj/*/*/*/*.d $(BUILD)/obj/*/*/*/*/*.d $(BUILD)/obj/*/*/*/*/*/*.d)

.PHONY: install
install: $(BINS) ## Copy the commands to PREFIX/bin
	install -D -t $(DESTDIR)$(PREFIX)/bin $^

.PHONY: uninstall
uninstall: ## Remove the commands from PREFIX/bin
	rm -f $(CMDS:%=$(DESTDIR)$(PREFIX)/bin/%)

.PHONY: clean
clean: ## Remove what was built
	rm -rf build/obj build/bin build/cxxflags build/version build/pch.h.gch build/libempiric.a build/unit build/times_two.so build/werror $(TF)

.PHONY: image
image: ## Build the image to publish and test it; needs Docker, not Linux
	scripts/image.sh --version $(VERSION)

.PHONY: changes
changes: ## Print what the next release changes, from the commits; needs git
	scripts/changes.sh

##@ Checks

.PHONY: unit
unit: $(BUILD)/unit ## Run the unit tests alone, in seconds
	$<

.PHONY: test
test: build unit $(BUILD)/times_two.so ## Run the unit tests, then those of tests/, on a new build
	EMPIRIC_BUILD=$(BUILD) EMPIRIC_VERSION=$(VERSION) scripts/test.sh

.PHONY: format
format: ## Format the code of src/
	scripts/format.sh

.PHONY: lint
lint: $(TF) ## Check the code of src/ with clang-tidy
	scripts/lint.sh

.PHONY: check
check: ## Check before a commit: check-tests, then check-code
	$(MAKE) check-tests
	$(MAKE) check-code

# The two parts of check, which the workflow runs at once, on machines of their own.
.PHONY: check-tests
check-tests: ## A build without warnings and all the tests on it
	$(MAKE) test WERROR=1

.PHONY: check-code
check-code: $(TF) ## The format and the lint of src/, with no build
	scripts/format.sh --check
	scripts/lint.sh

##@ Help

.PHONY: help
help: ## Show this help
	@awk 'BEGIN {FS = ":.*##"; printf "\nUsage:\n  make \033[36m<target>\033[0m\n"} /^[a-zA-Z_0-9-]+:.*?##/ { printf "  \033[36m%-14s\033[0m %s\n", $$1, $$2 } /^##@/ { printf "\n\033[1m%s\033[0m\n", substr($$0, 5) } ' $(firstword $(MAKEFILE_LIST))
