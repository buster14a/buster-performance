# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Offline verification and replay Makefile for Buster #7187 disputed startup comparisons trace.
# Runs zero compiler executables and builds analysis binaries only inside disposable temp dirs.
SHELL := /bin/bash
.SHELLFLAGS := -euo pipefail -c
.ONESHELL:
.NOTPARALLEL:
export LC_ALL := C
export SOURCE_DATE_EPOCH := 1700000000
CC ?= cc
CFLAGS ?= -std=c17 -O2 -Wall -Wextra -Werror
prior := ../../relink-qualification-7187-2027-01-01

.DEFAULT_GOAL := replay
.PHONY: baseline replay verify-pins

verify-pins:
	@sha256sum --quiet -c SHA256SUMS
	echo "PINS_SHA256_OK"

baseline: verify-pins
	@tmp=$$(mktemp -d)
	trap 'rm -rf -- "$$tmp"' EXIT
	cp "$(prior)"/raw/00-f0-{0,1056}.log "$$tmp/"
	grep '  raw/00-f0-0\.log$$' baseline/f9debacd24-raw.sha256 | awk -v f="$$tmp/00-f0-0.log" '{print $$1 "  " f}' | sha256sum --quiet -c -
	grep '  raw/00-f0-1056\.log$$' baseline/f9debacd24-raw.sha256 | awk -v f="$$tmp/00-f0-1056.log" '{print $$1 "  " f}' | sha256sum --quiet -c -
	$(CC) $(CFLAGS) baseline/audit_baseline.c -o "$$tmp/audit_baseline"
	mkdir "$$tmp/out"
	"$$tmp/audit_baseline" "$$tmp/00-f0-0.log" "$$tmp/00-f0-1056.log" pins "$$tmp/out"
	for f in rounds-p0-00068.tsv rounds-p1056-00181.tsv summary-f9debacd24.tsv list-context-f9debacd24.tsv; do
	    cmp "baseline/$$f" "$$tmp/out/$$f"
	done
	echo "BASELINE_REPLAY_OK"

replay: verify-pins
	@if [[ ! -d streams || ! -d holds || ! -d records || ! -d tables ]]; then
	    echo "TRACE_NOT_COLLECTED: live trace outputs missing; see ../README.md" >&2
	    exit 2
	fi
	(cd lists && sha256sum --quiet -c ../lists.sha256)
	(cd queue && sha256sum --quiet -c streams.sha256)
	# Verify all 8 holds (host-info + cyc0..cyc6) exited 0 on Ryzen 7 9700X / CPU 2 / ASLR 2 / 4 KiB / 53-byte stage
	for id in host-info cyc0 cyc1 cyc2 cyc3 cyc4 cyc5 cyc6; do
	    test "$$(tail -1 "holds/$$id.log")" = exit=0
	    grep -q 'AMD Ryzen 7 9700X' "holds/$$id.log"
	done
	for id in cyc0 cyc1 cyc2 cyc3 cyc4 cyc5 cyc6; do
	    grep -q 'seal cpu=2 siblings=2 aslr=2 page=4096 stage_bytes=53' "holds/$$id.log"
	    grep -q 'Preflight hashes verified' "holds/$$id.log"
	    grep -q 'Persistent 16 copy inodes verified preflight' "holds/$$id.log"
	    grep -q 'Postflight hashes and 16 persistent inodes verified' "holds/$$id.log"
	done
	# Verify list invariants
	for pad in 0 1056; do
	    sort -cu "lists/f0-$$pad"
	    awk 'length($$0) != 108 { exit 1 }' "lists/f0-$$pad"
	done
	test "$$(wc -l < lists/f0-0)" = 23
	test "$$(wc -l < lists/f0-1056)" = 29
	# Decompress streams into temp dir and reproduce records/ and tables/ byte-for-byte
	tmp=$$(mktemp -d)
	trap 'rm -rf -- "$$tmp"' EXIT
	cp -R streams "$$tmp/"
	find "$$tmp/streams" -name '*.xz' -exec xz -T1 -d {} +
	for suffix in script out err stats; do
	    test "$$(find "$$tmp/streams" -name "*.$$suffix" | wc -l)" = 112
	done
	for cyc in 0 1 2 3 4 5 6; do
	    bid="cyc$${cyc}"
	    echo "=== $$bid ==="
	    cat "$$tmp/streams/$$bid/meta.txt"
	done | cmp - blocks-meta.txt
	mkdir "$$tmp/records" "$$tmp/tables"
	$(CC) $(CFLAGS) tools/extract_trace.c -o "$$tmp/extract_trace"
	"$$tmp/extract_trace" "$$tmp/streams" lists elf pins "$$tmp/records"
	for f in records/*.tsv; do cmp "$$f" "$$tmp/$$f"; done
	awk -f tools/crosscheck.awk \
	    pins/target-images.sha256 pins/schedule-28.tsv lists.sha256 \
	    lists/f0-0 lists/f0-1056 blocks-meta.txt elf/*.sections.tsv \
	    records/runs.tsv records/children-p0.tsv records/children-p1056.tsv \
	    records/target-mmaps-p0.tsv records/target-mmaps-p1056.tsv \
	    records/preexec-p0.tsv records/preexec-p1056.tsv \
	    records/target-events-p0-w03.tsv records/target-events-p0-w46.tsv \
	    records/target-events-p1056-w03.tsv records/target-events-p1056-w46.tsv
	$(CC) $(CFLAGS) tools/analyze_disputes.c -o "$$tmp/analyze_disputes" -lm
	"$$tmp/analyze_disputes" records lists elf pins "$$tmp/tables"
	for f in tables/*.tsv; do cmp "$$f" "$$tmp/$$f"; done
	bash tools/negative.sh "$$tmp"
	echo "REPLAY_ALL_OK"
