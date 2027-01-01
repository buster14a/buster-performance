# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Build the original probe in a fresh Debian 13 directory with LLVM 23.1.4.
# The list of inputs is separate from the compiler build.
SHELL := /bin/bash
.SHELLFLAGS := -euo pipefail -c
.ONESHELL:
export LC_ALL := C
export SOURCE_DATE_EPOCH := 1700000000
record := $(dir $(realpath $(lastword $(MAKEFILE_LIST))))
old := $(abspath $(record)../shared-lexer-7187-2027-01-01)/tools
pin := f52284f6477a5f5e152c898d10e7bf29f80410f1
flags := -std=c17 -O2 -Wall -Wextra -Werror
probes := -O2 -Wall -Wextra -Werror -Isrc/buster/tools/dev

.PHONY: prepare inputs controller
prepare:
	(cd "$(record)" && sha256sum --quiet -c pins.sha256)
	test "$$(git -C "$(BUSTER)" rev-parse $(pin)^{tree})" = ee0e46f44f4734fb1315e51768bea11fe3b11a1f
	git -C "$(BUSTER)" archive $(pin) src/buster | tar -xf -
	mkdir -p stage/tools
	cp "$(old)"/reference/*.c .
	patch -sp1 --fuzz=0 < "$(old)/adapt.patch"
	patch -sp1 --fuzz=0 < "$(old)/tiny.patch"
	cp wf_c_launch_timed.c fault-child.c
	patch -s --fuzz=0 fault-child.c < "$(old)/child.patch"
	clang $(probes) fault-child.c -o stage/tools/fault-child
	clang $(probes) "$(old)/places.c" -o stage/tools/places -lm
	cd stage && sha256sum -c "$(record)probes.sha256"

inputs:
	mkdir -p stage/wavefront-inputs
	clang -O2 src/buster/tools/ci/fetch-pinned.c -o fetch-pinned
	./fetch-pinned c-testsuite "$$PWD/stage/wavefront-inputs/c-testsuite"
	test "$$(git -C stage/wavefront-inputs/c-testsuite rev-parse HEAD)" = 5c7275656d751de0e68b2d340a95b5681858ed07
	printf 'int x;\n' > stage/int.c
	cd stage && sha256sum --quiet -c "$(record)sources.sha256"
	# Trial 4's content hash includes a name and length line per input.
	(cd wavefront-inputs/c-testsuite/tests/single-exec
	 for file in *.c; do printf '%s\t%s\n' "$$file" "$$(stat -c %s "$$file")"; cat "$$file"; done) | \
	    sha256sum | grep -Fx 'c3d04e616b1d58df0405747eadf43afbac9982c21dbe06a11bbaa72961e8e948  -'

controller:
	cd stage
	mkdir -p build tools
	clang $(flags) "$(record)capture.c" -o tools/capture
	clang $(flags) "$(record)decide.c" -o tools/decide
	cp "$(record)"{measure.mk,prior.tsv,probes.sha256,sources.sha256} .
	cp "$(record)"build/{frozen,trial}.sha256 build/
	cp "$(old)/places" tools/places-script
	sed -e 's/codex-7187-lexer/codex-7187-6b37d9a8/' -e 's/#7187 lexer/#7187 directive helpers/' "$(old)/hold" >tools/hold
	sha256sum tools/{capture,decide,hold,places-script} measure.mk prior.tsv probes.sha256 sources.sha256 build/{frozen,trial}.sha256 > controller.sha256
