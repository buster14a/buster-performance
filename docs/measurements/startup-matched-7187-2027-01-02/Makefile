# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Offline only. The measurement scripts are deliberately outside the target graph.
SHELL := /bin/bash
.SHELLFLAGS := -euo pipefail -c
export LC_ALL := C
export CC
CFLAGS ?= -O2
export CFLAGS
.PHONY: replay
replay:
	@bash replay.sh
