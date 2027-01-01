# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Use a fresh, empty current directory. This is an untimed probe.
SHELL := /bin/bash
.SHELLFLAGS := -eu -o pipefail -c
export LC_ALL := C
export SOURCE_DATE_EPOCH := 1700000000
here := $(dir $(abspath $(lastword $(MAKEFILE_LIST))))
pin := f52284f6477a5f5e152c898d10e7bf29f80410f1
tree := ee0e46f44f4734fb1315e51768bea11fe3b11a1f
host := $(file <$(here)../../build/host)
driver := $(host) -O1 -fno-strict-aliasing -fsigned-char -ffp-contract=off -Wall -Wextra -Werror -fno-pie -Isrc
link := -static -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info -Wl,-e,wf_cc_start
reader := -std=c17 -O2 -Wall -Wextra -Werror -Isrc/tests/compiler
readers := bin/judge bin/run bin/controls

.PHONY: check
check: $(readers) bin/check bin/good bin/mutant
	bin/controls > inputs/align.c
	for f in good.o mutant.o optimizer.o bin/good bin/mutant; do \
	    echo "$$f"; nm -S "$$f" | grep -E ' (wf_op_merge_lo|wf_lex_tile|wf_lex_tile_core)$$'; \
	done > symbols
	cmp symbols "$(here)symbols"
	rc=0; cmp -l bin/good bin/mutant > delta || rc=$$?; test $$rc = 1
	cmp delta "$(here)delta"
	sha256sum --quiet -c "$(here)binaries.sha256"
	bin/check inputs/*.c > verdict.tsv
	tail -1 verdict.tsv
	cmp verdict.tsv "$(here)verdict.tsv"
	sha256sum --quiet -c "$(here)streams.sha256"

prepared:
	test -n "$(BUSTER)" && test "$$(git -C "$(BUSTER)" rev-parse '$(pin)^{tree}')" = "$(tree)"
	mkdir bin data
	git -C "$(BUSTER)" archive $(pin) src | tar -xf -
	patch --fuzz=0 -p1 < "$(here)../../build/lexer.patch"
	patch --fuzz=0 -p1 < "$(here)../unit.patch"
	cp "$(here)../observe.h" src/buster/compiler/
	cp -a "$(here)../inputs" .
	cp "$(here)relation.c" inputs/
	touch $@

$(readers): bin/%: $(here)../%.c $(here)../judge.c prepared
	clang $(reader) "$<" -o $@

bin/check: $(here)check.c prepared
	clang $(reader) "$<" -o $@

optimizer.o: prepared
	clang $(driver) -DBUSTER_WF_EMBED_OPT -funique-internal-linkage-names -c src/buster/app/opt.c -o $@

good.o: prepared
	clang $(driver) -DBUSTER_WF_LEX_OWNER=1 -c src/buster/app/cc.c -o $@

# Apply only once both clean objects have finished, even under make -j.
mutant.o: bin/good
	patch --fuzz=0 -p1 < "$(here)lexer-error.patch"
	clang $(driver) -DBUSTER_WF_LEX_OWNER=1 -c src/buster/app/cc.c -o $@

bin/good bin/mutant: bin/%: %.o optimizer.o
	clang $^ -o $@ $(link)
