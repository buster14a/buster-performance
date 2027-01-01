# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# All defined symbols, including those without a size. Reject any other move.
SHELL := /bin/bash
.SHELLFLAGS := -euo pipefail -c
.ONESHELL:
export LC_ALL := C
dir := $(dir $(realpath $(lastword $(MAKEFILE_LIST))))
.PHONY: audit
audit:
	@sha256sum --quiet -c "$(dir)layout.sha256" -c "$(dir)candidate.sha256" -c unstripped.sha256
	tmp=$$(mktemp -d)
	trap 'rm -rf -- "$$tmp"' EXIT
	printf 'pad\tsymbol\tt6s_addr\tt7s_addr\tsize\tt6s_win\tt7s_win\tdelta\n'
	for pad in 0 528 1056 1584 2112 2640 3168 3696; do
	    for arm in t6s t7s; do
	        f=$$arm/p$$pad/buster-cc
	        readelf -Wl "$$f" >"$$tmp/$$arm.load"
	        readelf -WS "$$f" >"$$tmp/$$arm.sections"
	        objcopy --dump-section ".text_opt=$$tmp/$$arm.opt" "$$f" "$$tmp/check"
	        nm -Sn --defined-only "$$f" | sort -k4,4 >"$$tmp/$$arm.symbols"
	    done
	    for item in load sections opt; do cmp "$$tmp/t6s.$$item" "$$tmp/t7s.$$item"; done
	    for arm in t6s t7s; do
	        grep -vE ' (wf_skip_dir_line_end_fast|wf_warp_inactive_if|wf_if_short|wf_warp_directive_line)$$' \
	            "$$tmp/$$arm.symbols" >"$$tmp/$$arm.others"
	        awk 'NR==FNR{guard[$$1]=1;next} $$4 in guard{found++} END{if(found!=11)exit 1}' \
	            t6s/hits-1584 "$$tmp/$$arm.others"
	    done
	    cmp "$$tmp/t6s.others" "$$tmp/t7s.others"
	    for symbol in wf_warp_directive_line wf_if_short wf_skip_dir_line_end_fast wf_warp_inactive_if; do
	        for arm in t6s t7s; do
	            awk -v sym="$$symbol" '$$4==sym && $$3=="t" {n++;print $$1,$$2} END{if(n!=1)exit 1}' "$$tmp/$$arm.symbols" >"$$tmp/$$arm.addr"
	        done
	        read -r old oldsize <"$$tmp/t6s.addr"
	        read -r new size <"$$tmp/t7s.addr"
	        test "$$oldsize" = "$$size"
	        a=$$((16#$$old)); b=$$((16#$$new))
	        delta=$$((b-a)); sign=+
	        if ((delta<0)); then sign=-; delta=$$((-delta)); fi
	        test "$$delta" -gt 0
	        printf '%s\t%s\t%x\t%x\t%x\t%x\t%x\t%s0x%x\n' "$$pad" "$$symbol" "$$a" "$$b" "$$((16#$$size))" \
	            "$$((a&-65536))" "$$((b&-65536))" "$$sign" "$$delta"
	    done
	done
