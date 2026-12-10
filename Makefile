# tfvfs needs libfuse3 and its headers: libfuse3-dev on Debian, fuse3-devel on
# Fedora. It builds on Linux only: macOS has no FUSE of its own.
#
# compile_flags.txt has the same flags for clangd.
#
#   make           builds ./tfvfs
#   make install   copies it to $(PREFIX)/bin
#   make clean

CC ?= cc
CFLAGS ?= -O1 -g
CFLAGS += -std=gnu11 -Wall -Wextra $(shell pkg-config --cflags fuse3)
LDLIBS += $(shell pkg-config --libs fuse3)
PREFIX ?= /usr/local

tfvfs: tfvfs.c
	$(CC) $(CFLAGS) $(LDFLAGS) -o $@ $< $(LDLIBS)

install: tfvfs
	install -D tfvfs $(DESTDIR)$(PREFIX)/bin/tfvfs

clean:
	rm -f tfvfs

.PHONY: install clean
