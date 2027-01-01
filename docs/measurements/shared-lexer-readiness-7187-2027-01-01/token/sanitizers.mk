# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Untimed. Start here only after both token checks ran in separate directories.
SHELL := /bin/bash
.SHELLFLAGS := -eu -o pipefail -c
export LC_ALL := C
export SOURCE_DATE_EPOCH := 1700000000
export ASAN_OPTIONS := detect_leaks=1:halt_on_error=1
export UBSAN_OPTIONS := print_stacktrace=1:halt_on_error=1
unexport CPATH C_INCLUDE_PATH CPLUS_INCLUDE_PATH
here := $(dir $(abspath $(lastword $(MAKEFILE_LIST))))
flags := -std=c17 -O1 -g -fno-omit-frame-pointer -fsanitize=address,undefined -no-pie -Werror -Wall -Wextra
SANCC ?= clang-19
includes := $(if $(findstring gcc,$(SANCC)),-isystem,-I) "$(OWN)/base/src/tests/compiler"

.PHONY: check
check:
	test -n "$(OWN)" && test -n "$(SINGLE)"
	(cd "$(OWN)" && sha256sum --quiet -c "$(here)binaries.sha256")
	(cd "$(SINGLE)" && sha256sum --quiet -c "$(here)single/binaries.sha256")
	mkdir -p own/bin single/bin
	$(SANCC) --version | head -1
	for n in judge run controls suite; do $(SANCC) $(flags) $(includes) "$(here)$$n.c" -o own/bin/$$n; done
	$(SANCC) $(flags) $(includes) "$(here)single/check.c" -o single/bin/check
	cp own/bin/{judge,run,controls} single/bin/
	cp "$(OWN)"/bin/{lost,sound}-{cc,opt} own/bin/
	cp "$(SINGLE)"/bin/{good,mutant} single/bin/
	for d in own single; do cp -a "$(here)inputs" "$$d/"; (cd "$$d"; bin/controls > inputs/align.c); done
	cd own; bin/suite > summary.tsv; cmp summary.tsv "$(here)summary.tsv"; \
	    sha256sum --quiet -c "$(here)streams.sha256"; tail -1 summary.tsv
	cd single; mkdir data; cp "$(here)single/relation.c" inputs/; bin/check inputs/*.c > verdict.tsv; \
	    cmp verdict.tsv "$(here)single/verdict.tsv"; sha256sum --quiet -c "$(here)single/streams.sha256"; tail -1 verdict.tsv
	@echo 'Matched both transcripts and 2354 saved input and stream hashes with the standalone readers under ASan and UBSan.'
