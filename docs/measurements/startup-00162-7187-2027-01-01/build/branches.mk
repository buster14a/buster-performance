# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Match each observed return PC to the five-byte direct call ending there.
# Check the instruction at the measured entry independently of perf.
SHELL := /bin/bash
.SHELLFLAGS := -euo pipefail -c
.ONESHELL:
export LC_ALL := C
root := $(abspath $(dir $(realpath $(lastword $(MAKEFILE_LIST))))..)
.PHONY: branches
branches:
	@tmp=$$(mktemp -d)
	trap 'rm -rf -- "$$tmp"' EXIT
	printf 'arm\tpad\tcaller\tcall_ip\tcall_encoding\tobserved_return\tcallee\ttarget\tfirst_instruction\n'
	for pad in 0 3168 3696; do
	    for arm in t5s t6s t6p; do
	        f=$$arm/p$$pad/buster-cc
	        hits="$(root)/entries/00162-$$arm-$$pad.log"
	        sha256sum "$$f" | cmp - <(head -1 "$$hits" | sed 's@  bins/@  @')
	        for fn in wf_handle_directive wf_warp_inactive_if wf_skip_dir_line_end_fast; do
	            objdump -d -Mintel --disassemble="$$fn" "$$f" >"$$tmp/$$fn"
	        done
	        caller=wf_handle_directive
	        for fn in wf_warp_inactive_if wf_skip_dir_line_end_fast; do
	            read -r entry ret < <(awk -v name="$$fn" '$$1=="HIT" && $$4==name{print $$2,$$3}' "$$hits")
	            ip=$$(printf '%x' "$$((16#$$ret-5))")
	            call=$$(awk -v ip="$$ip:" -v address="$$entry" -v label="<$$fn>" '
	                $$1==ip && $$2=="e8" && $$7=="call" && $$8""==address"" && $$9==label {print $$2 $$3 $$4 $$5 $$6}
	            ' "$$tmp/$$caller")
	            first=$$(awk -F '\t' -v entry="$$entry:" '$$1 ~ (" " entry "$$") {gsub(/ +/," ",$$3);print $$3}' "$$tmp/$$fn")
	            test "$${#call}" = 10
	            test -n "$$first"
	            printf '%s\t%s\t%s\t%s\t%s\t%s\t%s\t%s\t%s\n' "$$arm" "$$pad" "$$caller" "$$ip" "$$call" "$$ret" "$$fn" "$$entry" "$$first"
	            caller=$$fn
	        done
	    done
	done
