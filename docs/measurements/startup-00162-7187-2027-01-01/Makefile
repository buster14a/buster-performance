# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Offline only. "freeze" can run before the uninstrumented comparison.
SHELL := /bin/bash
.SHELLFLAGS := -euo pipefail -c
.ONESHELL:
.NOTPARALLEL:
export LC_ALL := C
.DEFAULT_GOAL := replay
root := $(CURDIR)
prior := ../relink-qualification-7187-2027-01-01
stage := /home/david/buster-fast-bench/7187-gate-00162-6b38047
flags := -std=c17 -O2 -Wall -Wextra -Werror $(CFLAGS)
.PHONY: freeze
freeze:
	@(cd "$(prior)" && sha256sum --quiet -c "$(root)/pins.sha256" -c SHA256SUMS)
	for f in build/{frozen,trial,layout,private}.sha256 probes.sha256 sources.sha256 direct.tsv conditional.tsv focus.tsv; do
	    cmp "$$f" "$(prior)/$$f"
	done
	tmp=$$(mktemp -d)
	trap 'rm -rf -- "$$tmp"' EXIT
	cp direct.tsv conditional.tsv focus.tsv slice.tsv selection.mk "$$tmp"
	$(MAKE) --no-print-directory -sC "$$tmp" -f selection.mk lists prefix="$(stage)"
	cmp lists.sha256 "$$tmp/lists.sha256"
	$(CC) $(flags) capture.c -o "$$tmp/capture"
	$(CC) $(flags) test.c -o "$$tmp/test"
	"$$tmp/test" >"$$tmp/cases"
	{ tail -n +2 slice.tsv | sed 's/^/0\t/'; tail -n +2 focus.tsv | cut -f1-3 | sed 's/^/1\t/'; } | cmp - "$$tmp/cases"
	echo 'Verified the pins, both selections, 21 launch lists, five independent vetoes and the 00129 guard.'
include verify.mk diagnostics.mk
include history.mk
