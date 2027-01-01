# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Use a private set of headers, CRT objects and archives with upstream
# LLVM 23.1.4. No pacman installation or changes to the host's runtime.
ifndef SYSROOT
$(error Set SYSROOT to the absolute path of the unpacked dependency tree)
endif
sys := $(realpath $(SYSROOT))
gcc := $(sys)/usr/lib/gcc/x86_64-pc-linux-gnu/16
LIBDIR := $(sys)/usr/lib
include $(dir $(realpath $(lastword $(MAKEFILE_LIST))))experiment.mk
override host := --sysroot=$(sys) $(host)
$(eval override link = --sysroot=$(sys) -B$(gcc) -L$(gcc) $(value link))

.PHONY: check-runtime
check-runtime:
	cd "$(sys)" && sha256sum --quiet -c "$(here)runtime.sha256"
verify-inputs: check-runtime
