# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Build the stage in scratch. The offline reader regenerates the same metadata.
SHELL := /bin/bash
.SHELLFLAGS := -euo pipefail -c
.ONESHELL:
.NOTPARALLEL:
export LC_ALL := C
export SOURCE_DATE_EPOCH := 1700000000
here := $(dir $(realpath $(lastword $(MAKEFILE_LIST))))
pin := $(here)../startup-00162-7187-2027-01-01
stage ?= /home/david/buster-fast-bench/7187-aa-7187-6b380ca881
.PHONY: metadata setup

metadata:
	@cd "$(pin)"
	sha256sum --quiet -c "$(here)pins.sha256"
	cd "$(CURDIR)"
	mkdir build
	cp "$(pin)"/{selection.mk,focus.tsv,direct.tsv,conditional.tsv,slice.tsv,sources.sha256,probes.sha256} .
	cp "$(pin)/build/candidate.sha256" build/
	cp "$(here)"/{measure.mk,position.c,pins.sha256,PLAN.md} .
	sed -e 's/neon-7187-852d003f/astra-7187-6b380ca8/' -e 's/00162.c /A-A /' "$(pin)/hold" > hold
	grep -E '  tools/(capture|places-script)$$' "$(pin)/checks/controller.sha256" >fixed.sha256
	grep '  t7s-' "$(pin)/build/places.sha256" >build/places.sha256
	for slots in frozen:t4p,t4s trial:t5p,t5s private:t6p layout:t6s; do
	    roles=$${slots#*:}
	    for role in $${roles//,/ }; do
	        sed "s@  t7s/@  $$role/@" build/candidate.sha256
	    done >"build/$${slots%:*}.sha256"
	done
	cat build/{candidate,frozen,trial,private,layout}.sha256 | sort -k2 >images.sha256
	test "$$(wc -l < images.sha256)" = 56
	$(MAKE) --no-print-directory -sf selection.mk lists prefix="$(stage)"
	# The launcher insists on ascending paths. Map the two sorted filler
	# runs in F through equal-length directory aliases. Keep 00162.c literal.
	for pad in 0 3168 3696; do
	    cp "lists/f0-$$pad" "lists/L0-$$pad"
	    awk '{line[NR]=$$0} /\/00162\.c$$/ {at=NR; n++}
	        END {if(n!=1 || at<=1) exit 1
	             print line[at]
	             for(i=2;i<=NR;i++) {
	                 file=line[i==at ? 1 : i]
	                 sub(/single-exec/, i<at ? "slot0000001" : "slot0000002", file)
	                 print file
	             }}' "lists/L0-$$pad" > "lists/F0-$$pad"
	    head -1 "lists/F0-$$pad" | cmp - "lists/s0-$$pad"
	    sort -cu "lists/F0-$$pad"
	    sed 's@/slot000000[12]/@/single-exec/@' "lists/F0-$$pad" | sort | cmp - "lists/L0-$$pad"
	done
	(cd lists && sha256sum [FL]0-* s[02]-*) >lists.sha256
	sha256sum PLAN.md measure.mk hold pins.sha256 position.c fixed.sha256 probes.sha256 sources.sha256 \
	    images.sha256 build/*.sha256 lists.sha256 >metadata.sha256

# Supply the pinned probes, capture, places-script, sources and bins/t7s first.
setup: metadata
	@sha256sum --quiet -c fixed.sha256 -c probes.sha256 -c sources.sha256
	(cd bins && sha256sum --quiet -c ../build/candidate.sha256)
	for alias in slot0000001 slot0000002; do
	    ln -s single-exec "wavefront-inputs/c-testsuite/tests/$$alias"
	done
	gcc -std=c17 -O2 -Wall -Wextra -Werror -I"$(pin)" position.c -o tools/position
	sha256sum metadata.sha256 tools/position >controller.sha256
	for role in t4p t4s t5p t5s t6p t6s; do
	    test ! -e "bins/$$role"
	    cp -R --reflink=never bins/t7s "bins/$$role"
	done
	(cd bins && sha256sum --quiet -c ../images.sha256)
	sha256sum controller.sha256
