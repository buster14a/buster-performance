# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# In the Debian probe/stage directory after prepare.mk prepare inputs controller.
SHELL := /bin/bash
.SHELLFLAGS := -euo pipefail -c
.ONESHELL:
r := $(dir $(realpath $(lastword $(MAKEFILE_LIST))))
t := $(abspath $(r)../startup-00129-7187-2027-01-01)
flags := -std=c17 -O2 -Wall -Wextra -Werror
export LC_ALL := C
export SOURCE_DATE_EPOCH := 1700000000
.PHONY: controller install-images
controller:
	@(cd "$(t)" && sha256sum --quiet -c "$(r)pins.sha256" -c SHA256SUMS)
	(cd "$(t)/../directive-helpers-7187-2027-01-01" && sha256sum --quiet -c "$(t)/prior.sha256" -c SHA256SUMS -c pins.sha256)
	cmp probes.sha256 "$(r)probes.sha256"
	cmp sources.sha256 "$(r)sources.sha256"
	sha256sum --quiet -c probes.sha256 -c sources.sha256
	grep '  tools/places-script$$' "$(t)/checks/controller.sha256" | sha256sum --quiet -c -
	for f in frozen trial layout; do cmp "$(r)build/$$f.sha256" "$(t)/build/$$f.sha256"; done
	cp "$(r)"build/{frozen,trial,layout,private,places}.sha256 build/
	cp "$(r)"{measure.mk,selection.mk,direct.tsv,conditional.tsv,focus.tsv} .
	cp "$(r)lists.sha256" planned.sha256
	cp "$(r)hold" tools/hold
	make -sf selection.mk census | cmp conditional.tsv -
	make -sf selection.mk focus-table | cmp focus.tsv -
	clang $(flags) "$(r)capture.c" -o tools/capture
	clang $(flags) "$(r)decide.c" -o tools/decide
	sha256sum tools/{capture,decide,hold,places-script} measure.mk selection.mk direct.tsv conditional.tsv \
	    focus.tsv planned.sha256 probes.sha256 sources.sha256 build/{frozen,trial,layout,private,places}.sha256 >controller.sha256
	sha256sum controller.sha256

install-images:
	@test -d "$(IMAGES)/t6p"
	mkdir bins
	for arm in t4p t4s t5p t5s t6p t6s; do
	    for pad in 0 528 1056 1584 2112 2640 3168 3696; do
	        f=$$arm/p$$pad/buster-cc
	        install -D -m 755 "$(IMAGES)/$$f" "bins/$$f"
	    done
	done
	cd bins && sha256sum --quiet -c ../build/frozen.sha256 -c ../build/trial.sha256 -c ../build/layout.sha256 -c ../build/private.sha256
