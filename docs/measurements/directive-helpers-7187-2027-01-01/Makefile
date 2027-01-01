# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# An offline replay runs no Buster executable and needs no benchmark host.
SHELL := /bin/bash
.SHELLFLAGS := -euo pipefail -c
.ONESHELL:
.DEFAULT_GOAL := replay
export LC_ALL := C
record := $(CURDIR)
t4 := ../shared-lexer-readiness-7187-2027-01-01
pads := 0 528 1056 1584 2112 2640 3168 3696
# Used only to hash the original argument strings. No access to this path.
measured := /home/david/buster-fast-bench/7187-directive-6b37d9a8

.PHONY: replay history inputs ownership
history:
	@$(MAKE) --no-print-directory -sf history.mk history

inputs:
	@sha256sum --quiet -c pins.sha256
	awk -F '\t' 'NR==1 || $$1==2 && $$9==28' "$(t4)/tables/stability.tsv" | cmp prior.tsv -
	test "$$(wc -l <prior.tsv)" = 5
	cat "$(t4)"/build/t4{p,s}.sha256 | cmp build/frozen.sha256 -
	(cat "$(t4)/build/fault-child.sha256"; grep '  tools/places$$' "$(t4)/build/probe-tools.sha256") | cmp probes.sha256 -
	test "$$(wc -l <sources.sha256)" = 221
	cut -c67- sources.sha256 | cmp - <(printf 'wavefront-inputs/c-testsuite/tests/single-exec/%05d.c\n' {1..220}; echo int.c)
	printf 'int x;\n' | sha256sum | cut -c1-64 | cmp - <(tail -1 sources.sha256 | cut -c1-64)
	tmp=$$(mktemp -d)
	trap 'rm -rf -- "$$tmp"' EXIT
	cp prior.tsv "$$tmp"
	$(MAKE) --no-print-directory -s -C "$$tmp" -f "$(record)/measure.mk" lists prefix="$(measured)"
	cmp lists.sha256 "$$tmp/lists.sha256"
	echo 'Historical cases, probe identities, input names and launch lists verified.'

ownership:
	@cmp checks/owner.added checks/user.added
	cmp checks/abi.log "$(t4)/checks/static/abi-final.txt"
	grep '^lex.c' checks/ir-owners.txt | cmp - <(grep '^lex.c' "$(t4)/checks/static/ir-owners.txt")
	for file in imports exports; do
	    comm -13 checks/t4s.$$file checks/t5s.$$file | cmp build/shared.txt -
	done
	test -z "$$(comm -23 checks/t4s.exports checks/t5s.exports)"
	comm -23 checks/t4s.imports checks/t5s.imports | cmp build/retired.txt -
	test -z "$$(comm -23 build/shared.txt "$(t4)/checks/static/t4s/closure")"
	sed -nE 's/^hidden .* @(wf_[[:alnum:]_]+)\(.*/\1/p' checks/signatures.txt | sort | cmp build/shared.txt -
	test "$$(wc -l <build/shared.txt)" = 15
	sethash=$$(cut -d' ' -f1 "$(t4)/checks/static/t4s/refs.tsv" | sha256sum | cut -d' ' -f1)
	edges=$$(sha256sum "$(t4)/checks/static/t4s/closure" | cut -d' ' -f1)
	for phase in 0 528 1056 1584; do
	    for arm in t4s t5s; do
	        grep -Fqx "$$sethash  audit/special-$$phase/$$arm.list" checks/specialization.log
	    done
	    grep -Fqx "$$edges  audit/special-$$phase/closure" checks/specialization.log
	done
	test "$$(grep -Fxc '20044 fixed storage relocations in t5s' checks/specialization.log)" = 4
	test "$$(grep -Fxc 'direct-call closure 504, overlap with fixed storage references 0' checks/specialization.log)" = 4
	test "$$(grep -Fxc '132 lexer definitions, one each' checks/ownership.log)" = 8
	awk -F '\t' '
	    NR==FNR && FNR==1 {for(i=2;i<=5;i++) arm[i]=$$i;next}
	    NR==FNR {for(p=0;p<=3696;p+=528) for(i=2;i<=5;i++) want[p,arm[i],$$1]=$$i;next}
	    FNR==1 {next}
	    {key=$$1 SUBSEP $$2 SUBSEP $$3; if(!(key in want) || seen[$$1,$$2,$$4]++ || NF!=6)exit 1; got[key]++}
	    END {for(key in want) if(want[key]!=got[key])exit 1}
	' build/counts.tsv checks/functions.tsv
	for pad in $(pads); do
	    awk -v pad="$$pad" 'NR>1 && $$1==pad{print $$6}' checks/calls.tsv | sort -u | cmp build/shared.txt -
	done
	awk -F '\t' '
	    FNR==1 {next}
	    NR==FNR && $$2=="t5s" {address[$$1,$$3]=substr($$4,11);next}
	    NR!=FNR {
	        tail=($$2=="wf_dm_define_now_cold" && $$6=="wf_pp_undef_id")
	        if(address[$$1,$$6]!=$$5 || $$4!=(tail?"jmp":"call") || seen[$$1,$$3]++) exit 1
	        n++; jumps+=tail
	    }
	    END {if(n!=240 || jumps!=8)exit 1}
	' checks/functions.tsv checks/calls.tsv
	echo 'Verified ownership counts, 232 calls and eight tail jumps, fixed references and direct-call sets.'

replay: inputs ownership
	@sha256sum --quiet -c SHA256SUMS
	tmp=$$(mktemp -d)
	trap 'rm -rf -- "$$tmp"' EXIT
	$(CC) -std=c17 -O2 -Wall -Wextra -Werror $(CFLAGS) decide.c -o "$$tmp/decide"
	for arm in t4p t4s t5p t5s; do
	    for level in 0 2; do
	        file=checks/$$arm-O$$level.places
	        case $$arm in
	            t4*) cmp "$$file" "$(t4)/$$file"; hashes=build/frozen.sha256;;
	            t5*) hashes=build/trial.sha256;;
	        esac
	        for pad in $(pads); do grep -F "  $$arm/p$$pad/buster-cc" "$$hashes"; done | cmp - <(head -8 "$$file")
	        test "$$(grep -c '^placement\[' "$$file")" = 8
	        test "$$level" = 0 && n=7 || n=10
	        tail -1 "$$file" | grep -q "^check-placements: PASS (8 binaries, $$n/$$n symbols have 8 distinct addr"
	    done
	done
	echo 'All 32 images match the placement receipts for both modes.'
	for b in {0..16}; do
	    name=$$(printf 'block-%02d' "$$b")
	    hold=holds/$$name.log
	    grep -q '^model name.*9700X' "$$hold"
	    grep -qx 'cpu=2 siblings=2 aslr=2 page=4096 stage_bytes=53' "$$hold"
	    grep -Eqx "command: make --no-print-directory -sf measure.mk acquire BLOCK=$$b[[:space:]]*" "$$hold"
	    grep -qx 'Postflight hashes verified' "$$hold"
	    test "$$(tail -1 "$$hold")" = exit=0
	    rc=0
	    "$$tmp/decide" "$$b" > "$$tmp/table" || rc=$$?
	    test "$$rc" = 0 || test "$$rc" = 1 || exit "$$rc"
	    cmp "checks/$$name.tsv" "$$tmp/table"
	    if test "$$b" = 0; then
	        first=$$rc
	        cp "$$tmp/table" "$$tmp/results"
	        test "$$(wc -l <"$$tmp/table")" = 5
	    else
	        test "$$(wc -l <"$$tmp/table")" = 222
	        tail -n +2 "$$tmp/table" >> "$$tmp/results"
	    fi
	    if test "$$rc" = 1; then
	        echo "STOP $$name" | cmp STOP -
	        break
	    fi
	done
	test "$$(find raw -type f | wc -l)" = "$$((3 + 2*b))"
	test "$$(find holds -name 'block-*.log' | wc -l)" = "$$((1 + b))"
	cmp results.tsv "$$tmp/results"
	head -5 "$$tmp/results"
	if test "$$rc" = 1; then
	    echo "Reproduced the fault veto at $$name. No later block was run."
	else
	    test ! -f STOP
	    echo 'All 3,536 decisions passed after the four preliminary cases.'
	fi
	$(MAKE) --no-print-directory -s -C "$$tmp" -f "$(record)/negative.mk" RECORD="$(record)" EXPECTED="$$first" >"$$tmp/negative.log"
	cmp checks/negative.log "$$tmp/negative.log"
	echo 'Rejected 19 damaged records, then reproduced the restored table.'
	if test "$(REQUIRE_PASS)" = 1; then exit "$$rc"; fi
