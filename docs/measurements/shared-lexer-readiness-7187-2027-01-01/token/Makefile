# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Use a fresh, empty current directory. No source checkout is edited.
SHELL := /bin/bash
export LC_ALL := C
export SOURCE_DATE_EPOCH := 1700000000
here := $(dir $(abspath $(lastword $(MAKEFILE_LIST))))
pin := f52284f6477a5f5e152c898d10e7bf29f80410f1
tree := ee0e46f44f4734fb1315e51768bea11fe3b11a1f
host := -march=x86-64-v4 -maes -mgfni -mvaes -mavx512vbmi -mavx512vbmi2 -mavx512vpopcntdq -mavx512bitalg -mavx512vnni -mtune=znver5
driver := $(host) -O1 -fno-strict-aliasing -fsigned-char -ffp-contract=off -Wall -Wextra -Werror -fno-pie
link := -static -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info -Wl,-e,wf_cc_start
readers := bin/judge bin/run bin/controls bin/suite
probes := bin/sound-cc bin/sound-opt bin/lost-cc bin/lost-opt

.PHONY: check
check: $(readers) $(probes)
	bin/controls > inputs/align.c
	sha256sum bin/* > binaries.sha256
	bin/suite > summary.tsv
	tail -1 summary.tsv
	cmp summary.tsv "$(here)summary.tsv"
	sha256sum --quiet -c "$(here)streams.sha256"

prepared:
	test -n "$(BUSTER)" && test "$$(git -C "$(BUSTER)" rev-parse '$(pin)^{tree}')" = "$(tree)"
	mkdir bin base
	set -o pipefail; git -C "$(BUSTER)" archive $(pin) src | tar -C base -xf -
	cp -a "$(here)inputs" .
	for v in sound lost; do set -e; mkdir -p $$v/src/buster/compiler; \
	    cp base/src/buster/compiler/unit.c "$(here)observe.h" $$v/src/buster/compiler/; \
	    patch -d $$v --fuzz=0 -p1 < "$(here)unit.patch"; done
	cp base/src/buster/compiler/pp.c lost/src/buster/compiler/
	patch -d lost --fuzz=0 -p1 < "$(here)pp.patch"
	touch $@

$(readers): bin/%: $(here)%.c $(here)judge.c prepared
	clang -std=c17 -O2 -Wall -Wextra -Werror -Ibase/src/tests/compiler "$<" -o $@

bin/sound-%: prepared
	clang $(driver) -Isound/src -Ibase/src base/src/buster/app/$*.c -o $@ $(link)

bin/lost-%: prepared
	clang $(driver) -Ilost/src -Ibase/src base/src/buster/app/$*.c -o $@ $(link)
