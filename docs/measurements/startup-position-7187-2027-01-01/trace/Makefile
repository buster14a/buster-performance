# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Offline replay and verification for Buster #7187 matched F/B/L position fault trace.
# Requires only a C17 compiler + libm, bash, GNU Make, coreutils, awk, sed, cmp, sha256sum, xz.
# Runs no compiler under test and requires no test binaries.
SHELL := /bin/bash
.SHELLFLAGS := -euo pipefail -c
.ONESHELL:
.NOTPARALLEL:
export LC_ALL := C
.DEFAULT_GOAL := replay
CC ?= cc
CFLAGS ?= -std=c17 -O2 -Wall -Wextra -Werror

.PHONY: replay clean-check

replay:
	@sha256sum --quiet -c SHA256SUMS
	(cd lists && sha256sum --quiet -c ../lists.sha256)
	# Verify all 12 balanced holds + two disassembly holds exited 0 on CPU 2 / 9700X / ASLR 2 / 4 KiB / 53-byte stage
	for id in host-info host-spawni p0_w0 p3168_w0 p3696_w0 p0_w1 p3168_w1 p3696_w1 p0_w2 p3168_w2 p3696_w2 p0_w3 p3168_w3 p3696_w3; do
	    test "$$(tail -1 "holds/$$id.log")" = exit=0
	    grep -q 'AMD Ryzen 7 9700X' "holds/$$id.log"
	done
	for id in p0_w0 p3168_w0 p3696_w0 p0_w1 p3168_w1 p3696_w1 p0_w2 p3168_w2 p3696_w2 p0_w3 p3168_w3 p3696_w3; do
	    grep -q 'seal cpu=2 siblings=2 aslr=2 page=4096 stage_bytes=53' "holds/$$id.log"
	    grep -q 'Preflight hashes verified' "holds/$$id.log"
	    grep -q 'Postflight hashes verified' "holds/$$id.log"
	done
	(cd queue && sha256sum --quiet -c streams.sha256)
	cmp build/candidate.sha256 ../../startup-00162-7187-2027-01-01/build/candidate.sha256
	cmp probes.sha256 ../../startup-00162-7187-2027-01-01/probes.sha256
	cmp sources.sha256 ../../startup-00162-7187-2027-01-01/sources.sha256
	cmp fixed.sha256 ../freeze/fixed.sha256
	(cd checks && sha256sum --quiet -c <(grep '  t7s-' ../../../startup-00162-7187-2027-01-01/build/places.sha256))
	# Verify F and B list construction invariants directly from L
	for pad in 0 3168 3696; do
	    for k in F B L; do
	        sort -cu "lists/$${k}0-$$pad"
	        awk 'length($$0)!=108 {exit 1}' "lists/$${k}0-$$pad"
	        sed 's@/slot000000[12]/@/single-exec/@' "lists/$${k}0-$$pad" | sort | cmp - "lists/L0-$$pad"
	    done
	    awk '{line[NR]=$$0} /\/single-exec\/00162\.c$$/ {at=NR; n++}
	         END {if(n!=1 || at<=2) exit 1; print line[at];
	              for(i=2;i<=NR;i++) { f=line[i==at?1:i]; sub(/single-exec/, i<at?"slot0000001":"slot0000002", f); print f }}' \
	        "lists/L0-$$pad" | cmp - "lists/F0-$$pad"
	    awk '{line[NR]=$$0} /\/single-exec\/00162\.c$$/ {at=NR; n++}
	         END {if(n!=1 || at<=2) exit 1; print line[1]; print line[at];
	              for(i=3;i<=NR;i++) { f=line[i==at?2:i]; sub(/single-exec/, i<at?"slot0000001":"slot0000002", f); print f }}' \
	        "lists/L0-$$pad" | cmp - "lists/B0-$$pad"
	done
	# Compile C offline analyzer in a private temp dir and reproduce every table byte-for-byte
	tmp=$$(mktemp -d)
	trap 'rm -rf -- "$$tmp"' EXIT
	# Start from actual period-one event text and original child receipts.
	cp -R streams "$$tmp/"
	find "$$tmp/streams" -name '*.xz' -exec xz -T1 -d {} +
	for suffix in script out err stats; do
	    test "$$(find "$$tmp/streams" -name "*.$$suffix" | wc -l)" = 216
	done
	for w in {0..3}; do
	    for pad in 0 3168 3696; do
	        name=p"$$pad"_w$$w
	        echo "=== $$name ==="
	        cat "$$tmp/streams/$$name/meta.txt"
	    done
	done | cmp - blocks-meta.txt
	mkdir "$$tmp/records"
	$(CC) $(CFLAGS) extract_records.c -o "$$tmp/extract" -lm
	"$$tmp/extract" "$$tmp/streams" lists elf "$$tmp/records"
	for f in records/*.tsv; do cmp "$$f" "$$tmp/$$f"; done
	awk -f crosscheck.awk build/candidate.sha256 lists.sha256 lists/* blocks-meta.txt elf/*.sections.tsv records/runs.tsv records/children-*.tsv records/target-mmaps-*.tsv records/preexec-*.tsv records/target-events-*.tsv
	$(CC) $(CFLAGS) analyze_trace.c -o "$$tmp/analyze_trace" -lm
	mkdir -p "$$tmp/tables"
	"$$tmp/analyze_trace" records lists elf "$$tmp/tables"
	for f in summary.tsv contrasts.tsv preexec-sites.tsv fixed-sites.tsv variable-sites.tsv reconciliation.tsv balance-strata.tsv; do
	    cmp "tables/$$f" "$$tmp/tables/$$f"
	done
	# Negative / corruption checks on private copies (must exit 2)
	cp -a records "$$tmp/rec_bad"
	sed -i '2s/\t0\t0\t23\t23\t23/\t1\t0\t23\t23\t23/' "$$tmp/rec_bad/runs.tsv"
	rc=0; "$$tmp/analyze_trace" "$$tmp/rec_bad" lists elf "$$tmp/tables" >/dev/null 2>&1 || rc=$$?; test "$$rc" = 2
	cp -a records "$$tmp/rec_bad2"
	awk -F'\t' 'BEGIN{OFS="\t"} NR==2{$$12=$$12+1} {print}' "$$tmp/rec_bad2/children-p0.tsv" > "$$tmp/rec_bad2/children-p0.tsv.new"
	mv "$$tmp/rec_bad2/children-p0.tsv.new" "$$tmp/rec_bad2/children-p0.tsv"
	rc=0; "$$tmp/analyze_trace" "$$tmp/rec_bad2" lists elf "$$tmp/tables" >/dev/null 2>&1 || rc=$$?; test "$$rc" = 2
	echo "REPLAY_ALL_OK"
