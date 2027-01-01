# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# On Debian in the verified probe/stage directory from the pinned replay.
SHELL := /bin/bash
.SHELLFLAGS := -euo pipefail -c
.ONESHELL:
r := $(dir $(realpath $(lastword $(MAKEFILE_LIST))))
q := $(abspath $(r)../relink-qualification-7187-2027-01-01)
flags := -std=c17 -O2 -Wall -Wextra -Werror
export LC_ALL := C
export SOURCE_DATE_EPOCH := 1700000000
.PHONY: controller
controller:
	@(cd "$(q)" && sha256sum --quiet -c "$(r)pins.sha256" -c SHA256SUMS)
	cmp controller.sha256 "$(q)/checks/controller.sha256"
	sha256sum --quiet -c controller.sha256 -c sources.sha256 -c probes.sha256
	for f in build/{layout,trial,private,frozen}.sha256 probes.sha256 sources.sha256 direct.tsv conditional.tsv focus.tsv; do
	    cmp "$$f" "$(r)$$f"
	done
	cp "$(r)"build/{candidate,places}.sha256 build/
	cp "$(r)"{measure.mk,selection.mk,slice.tsv} .
	cp "$(r)hold" tools/hold
	clang $(flags) "$(r)capture.c" -o tools/capture
	clang $(flags) "$(r)decide.c" -o tools/decide
	tmp=$$(mktemp -d)
	trap 'rm -rf -- "$$tmp"' EXIT
	cp direct.tsv conditional.tsv focus.tsv slice.tsv selection.mk "$$tmp"
	make --no-print-directory -sC "$$tmp" -f selection.mk lists prefix="$(STAGE)"
	cp "$$tmp/lists.sha256" planned.sha256
	sha256sum tools/{capture,decide,hold,places-script} measure.mk selection.mk direct.tsv conditional.tsv \
	    focus.tsv slice.tsv planned.sha256 probes.sha256 sources.sha256 build/{frozen,trial,layout,private,candidate,places}.sha256 >controller.sha256
	sha256sum controller.sha256 planned.sha256
