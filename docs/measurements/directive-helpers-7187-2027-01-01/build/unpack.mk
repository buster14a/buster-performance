# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Extract only the headers and link inputs. The package cache is read-only.
SHELL := /bin/bash
.SHELLFLAGS := -euo pipefail -c
.ONESHELL:
root := $(dir $(realpath $(lastword $(MAKEFILE_LIST))))
PACKAGES ?= /var/cache/pacman/pkg
cache := $(realpath $(PACKAGES))

.PHONY: unpack
unpack:
	@test -n "$(cache)"
	(cd "$(cache)" && sha256sum -c "$(root)packages.sha256")
	mkdir sysroot
	mapfile -t files < <(cut -c67- "$(root)packages.sha256")
	tar -C sysroot -xf "$(cache)/$${files[0]}" usr/include usr/lib/{crt1.o,crti.o,crtn.o,libc.a}
	tar -C sysroot -xf "$(cache)/$${files[1]}" usr/lib/gcc/x86_64-pc-linux-gnu/16/{crtbeginT.o,crtend.o,libgcc.a,libgcc_eh.a}
	tar -C sysroot -xf "$(cache)/$${files[2]}" usr/include
	ln -s lib sysroot/usr/lib64
	ln -s usr/lib sysroot/lib
	ln -s usr/lib sysroot/lib64
	cd sysroot && sha256sum -c "$(root)runtime.sha256"
