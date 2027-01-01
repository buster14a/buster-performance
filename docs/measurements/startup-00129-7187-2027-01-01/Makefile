# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Offline only. No compiler under test is needed or executed by this replay.
SHELL := /bin/bash
.SHELLFLAGS := -euo pipefail -c
.ONESHELL:
.DEFAULT_GOAL := replay
export LC_ALL := C
root := $(CURDIR)
prior := ../directive-helpers-7187-2027-01-01
t4 := ../shared-lexer-readiness-7187-2027-01-01
measured := /home/david/buster-fast-bench/7187-00129-6b37ec77/run
flags := -std=c17 -O2 -Wall -Wextra -Werror $(CFLAGS)
pads := 0 528 1056 1584 2112 2640 3168 3696

.PHONY: replay pins diagnostics screen
replay: pins diagnostics screen

pins:
	@sha256sum --quiet -c SHA256SUMS -c checks/hardware.sha256
	(cd "$(prior)" && sha256sum --quiet -c "$(root)/prior.sha256" -c SHA256SUMS -c pins.sha256)
	for f in build/frozen.sha256 build/trial.sha256 probes.sha256 sources.sha256 prior.tsv; do
	    cmp "$$f" "$(prior)/$$f"
	done
	awk 'NR==1 || $$1==2 && $$9==28' "$(t4)/tables/stability.tsv" | cmp prior.tsv -
	tmp=$$(mktemp -d)
	trap 'rm -rf -- "$$tmp"' EXIT
	cp prior.tsv "$$tmp"
	$(MAKE) --no-print-directory -sC "$$tmp" -f "$(root)/measure.mk" lists prefix="$(measured)"
	cmp lists.sha256 "$$tmp/lists.sha256"
	grep -v '  tools/' checks/controller.sha256 | sha256sum --quiet -c -
	grep '  tools/hold$$' checks/controller.sha256 | sed 's@tools/hold@hold@' | sha256sum --quiet -c -
	for f in holds/{trace-before,entries,reads,trace-after,block-00}.log; do
	    grep -q '^model name.*9700X' "$$f"
	    test "$$(tail -1 "$$f")" = exit=0
	    test "$$(grep -c '^PSR' "$$f")" = 2
	done
	for f in holds/{trace-before,trace-after,block-00}.log; do
	    grep -qx 'cpu=2 siblings=2 aslr=2 page=4096 stage_bytes=53' "$$f"
	    grep -qx 'Postflight hashes verified' "$$f"
	done
	grep -qx 'command: make --no-print-directory -sf measure.mk acquire BLOCK=0' holds/block-00.log
	grep -qx 'Verified 40 images, 221 inputs, two probes and the controller' holds/block-00.log
	for arm in t4p t4s t5p t5s t6s; do
	    case $$arm in t4*) sums=frozen;; t5*) sums=trial;; t6s) sums=layout;; esac
	    for level in 0 2; do
	        rec=checks/$$arm-O$$level.places
	        if [[ $$arm != t6s ]]; then cmp "$$rec" "$(prior)/$$rec"; fi
	        for pad in $(pads); do grep -F "  $$arm/p$$pad/buster-cc" "build/$$sums.sha256"; done | cmp - <(head -8 "$$rec")
	        test "$$(grep -c '^placement\[' "$$rec")" = 8
	        n=10; if test "$$level" = 0; then n=7; fi
	        tail -1 "$$rec" | grep -q "^check-placements: PASS (8 binaries, $$n/$$n symbols have 8 distinct addr"
	    done
	    for pad in 1584 3696; do
	        f=trace/$$arm-$$pad.log
	        hash=$$(awk -v path="$$arm/p$$pad/buster-cc" '$$2==path {print $$1}' "build/$$sums.sha256")
	        head -1 "$$f" | grep -Fxq "# image $$arm $$pad $$hash $$(awk '$$2=="first-3696"{print $$1}' lists.sha256)"
	        for log in entries/$$arm-$$pad.log reads/$$arm-$$pad.log; do
	            if test -f "$$log"; then
	                test "$$(head -1 "$$log")" = "$$hash  bins/$$arm/p$$pad/buster-cc"
	                test "$$(tail -1 "$$log")" = 'STATUS 0'
	            fi
	        done
	    done
	done
	grep -hE '^[0-9a-f]{64}  (trace|entries|reads)/' holds/*.log > "$$tmp/diagnostics"
	test "$$(wc -l < "$$tmp/diagnostics")" = 22
	sha256sum --quiet -c "$$tmp/diagnostics"
	cp "$(t4)/build/release/cand.order" "$$tmp/order"
	patch --fuzz=0 -s "$$tmp/order" < build/order.patch
	(cd "$$tmp"; grep '  t6s/order$$' "$(root)/build/neon-link.log" | sed 's@t6s/order@order@' | sha256sum --quiet -c -)
	tail -8 build/neon-link.log | cmp build/layout.sha256 -
	sed -n 's/^+wf_/wf_/p' build/order.patch | sort > "$$tmp/wanted"
	test "$$(wc -l < "$$tmp/wanted")" = 11
	for pad in 1584 3696; do
	    awk '$$1=="HIT" && $$2~/^6[abc]/ {print $$4}' entries/t5s-$$pad.log | sort | cmp "$$tmp/wanted" -
	done
	for pad in $(pads); do
	    awk -v p="$$pad" '$$1==p && $$6==1 && $$4~/^6d/ {print $$2}' build/crossings.tsv | sort | cmp "$$tmp/wanted" -
	done
	echo 'Verified the four cases, five builds at eight placements, eleven moved symbols and five lock records.'

diagnostics:
	@tmp=$$(mktemp -d)
	trap 'rm -rf -- "$$tmp"' EXIT
	$(CC) $(flags) trace.c -o "$$tmp/read"
	digest=$$(awk '$$2=="first-3696"{print $$1}' lists.sha256)
	"$$tmp/read" "$$digest" | cmp trace.tsv -
	awk 'NR>1 {
	    if($$6!=1 || $$7!=2 || $$13!=31 || $$14<76 || $$14>78 || $$4!=$$6+$$7+$$11+$$12+$$13+$$14)exit 1
	    if($$11!=($$1=="t4s" || $$1=="t5s" ? 23:20) || $$12!=($$1~/p$$/ ? 8:7))exit 1
	} END{if(NR!=81)exit 1}' trace.tsv
	mkdir "$$tmp/trace" "$$tmp/build"
	cp build/{frozen,trial,layout}.sha256 "$$tmp/build/"
	cp sites.tsv "$$tmp/"
	cp trace/*.log "$$tmp/trace/"
	(
	    cd "$$tmp"
	    for change in '1s/70a6150c/c0ffee00/' 's/a03c01 ino=150922394/a03c01 ino=150922393/' '/^# round 4 /,$$s/ino=150922393/ino=42/' 's/^E 6ce630 /E 6ce631 /' 's/^E 6bdf60 6bdf60/E 6bdf60 6bd000/' '/^E 6a1290 /d' 's/stack_bytes=341/stack_bytes=340/' 's/^# events .*/# events 0/'; do
	        sed "$$change" "$(root)/trace/t5s-1584.log" > trace/t5s-1584.log
	        rc=0; ./read "$$digest" >/dev/null 2>error.log || rc=$$?
	        test "$$rc" = 2
	    done
	)
	echo 'Matched all 80 traced launches to their ELF sites. Only the three named fixed faults disappear. Rejected eight trace corruptions.'

screen:
	@tmp=$$(mktemp -d)
	trap 'rm -rf -- "$$tmp"' EXIT
	$(CC) $(flags) decide.c -o "$$tmp/decide"
	rc=0
	"$$tmp/decide" 0 >"$$tmp/results" || rc=$$?
	test "$$rc" = 0 || test "$$rc" = 1 || exit "$$rc"
	cmp results.tsv "$$tmp/results"
	cmp checks/block-00.tsv results.tsv
	if test "$$rc" = 0; then
	    test ! -e STOP
	    echo 'PASS block-00' | cmp PASS -
	else
	    test ! -e PASS
	    echo 'STOP block-00' | cmp STOP -
	fi
	$(MAKE) --no-print-directory -sf copies.mk | cmp checks/copies.tsv -
	$(MAKE) --no-print-directory -sf pairs.mk | cmp checks/pairs.tsv -
	$(MAKE) --no-print-directory -sC "$$tmp" -f "$(root)/negative.mk" RECORD="$(root)" EXPECTED="$$rc" | cmp checks/negative.log -
	cat results.tsv
	echo 'Reproduced 560 children, copy medians and paired signs. Rejected 24 screen corruptions.'
	if test "$(REQUIRE_PASS)" = 1; then exit "$$rc"; fi
