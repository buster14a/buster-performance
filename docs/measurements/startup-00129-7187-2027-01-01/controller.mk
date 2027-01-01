# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Run in stage, after the pinned prepare.mk prepare inputs controller.
SHELL := /bin/bash
.SHELLFLAGS := -euo pipefail -c
.ONESHELL:
r := $(dir $(realpath $(lastword $(MAKEFILE_LIST))))
p := $(abspath $(r)../directive-helpers-7187-2027-01-01)
flags := -std=c17 -O2 -Wall -Wextra -Werror
.PHONY: controller
controller:
	(cd "$(p)" && sha256sum --quiet -c "$(r)prior.sha256" -c SHA256SUMS -c pins.sha256)
	cmp probes.sha256 "$(r)probes.sha256"
	cmp sources.sha256 "$(r)sources.sha256"
	cmp prior.tsv "$(r)prior.tsv"
	cmp build/frozen.sha256 "$(r)build/frozen.sha256"
	cmp build/trial.sha256 "$(r)build/trial.sha256"
	sha256sum --quiet -c probes.sha256 -c sources.sha256
	clang $(flags) "$(r)capture.c" -o tools/capture
	clang $(flags) "$(r)decide.c" -o tools/decide
	cp "$(r)hold" tools/hold
	cp "$(r)"{trace.mk,entries.mk,reads.mk,measure.mk} .
	cp "$(r)build/layout.sha256" build/
	sha256sum tools/{capture,decide,hold,places-script} measure.mk prior.tsv probes.sha256 sources.sha256 \
	    build/{frozen,trial,layout}.sha256 trace.mk entries.mk reads.mk >controller.sha256
