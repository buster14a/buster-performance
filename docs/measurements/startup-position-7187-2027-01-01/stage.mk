# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Prepare an empty scratch directory. Reuse the pinned A/A list generator,
# role aliases and program inventory. The only new list is B (second).
SHELL := /bin/bash
.SHELLFLAGS := -euo pipefail -c
.ONESHELL:
.NOTPARALLEL:
export LC_ALL := C
export SOURCE_DATE_EPOCH := 1700000000
here := $(dir $(realpath $(lastword $(MAKEFILE_LIST))))
aa := $(here)../startup-aa-7187-2027-01-01
pin := $(here)../startup-00162-7187-2027-01-01
stage ?= /home/david/buster-fast-bench/7187-pos-6b3822799e9c01
.PHONY: metadata setup duplicate

metadata:
	@$(MAKE) --no-print-directory -sf "$(aa)/prepare.mk" metadata stage="$(stage)"
	cp "$(here)"/{PLAN.md,measure.mk,position.c} .
	sed -e 's/neon-7187-852d003f/codex-7187-6b382279/' -e 's/00162.c /position /' "$(pin)/hold" > hold
	for pad in 0 3168 3696; do
	    awk '{line[NR]=$$0} /\/00162\.c$$/{at=NR; n++}
	         END {if(n!=1 || at<=2)exit 1
	              print line[1]; print line[at]
	              for(i=3;i<=NR;i++){
	                  file=line[i==at?2:i]
	                  sub(/single-exec/, i<at?"slot0000001":"slot0000002",file)
	                  print file
	              }}' "lists/L0-$$pad" > "lists/B0-$$pad"
	    sed -n 2p "lists/B0-$$pad" | cmp - "lists/s0-$$pad"
	    for kind in B F L; do
	        list="lists/$${kind}0-$$pad"
	        sort -cu "$$list"
	        sed 's@/slot000000[12]/@/single-exec/@' "$$list" | sort | cmp - "lists/f0-$$pad"
	        awk 'length!=108{exit 1}' "$$list"
	    done
	done
	(cd lists && sha256sum [BFL]0-* s[02]-*) >lists.sha256
	sha256sum PLAN.md measure.mk hold pins.sha256 position.c fixed.sha256 probes.sha256 sources.sha256 \
	    images.sha256 build/*.sha256 lists.sha256 >metadata.sha256

# Supply the original capture, fault-child, places, places-script and inputs.
setup: metadata
	@sha256sum --quiet -c fixed.sha256 -c probes.sha256 -c sources.sha256
	for alias in slot0000001 slot0000002; do
	    ln -s single-exec "wavefront-inputs/c-testsuite/tests/$$alias"
	done
	gcc -std=c17 -O2 -Wall -Wextra -Werror -I"$(pin)" position.c -o tools/position
	sha256sum metadata.sha256 tools/position >controller.sha256
	sha256sum controller.sha256

# Run in the measurement directory, with only the pinned bins/t7s in bins.
duplicate:
	@cd bins
	sha256sum --quiet -c ../build/candidate.sha256
	for role in t4p t4s t5p t5s t6p t6s; do
	    test ! -e "$$role"
	    cp -R --reflink=never t7s "$$role"
	done
	sha256sum --quiet -c ../images.sha256
