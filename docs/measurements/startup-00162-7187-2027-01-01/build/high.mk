# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# High addresses redacted by the diagnostic recorder. Retain their user
# instruction or "K" for the kernel, where no instruction is disclosed.
SHELL := /bin/bash
.SHELLFLAGS := -euo pipefail -c
.ONESHELL:
export LC_ALL := C
root := $(abspath $(dir $(realpath $(lastword $(MAKEFILE_LIST))))..)
.PHONY: high
high:
	@printf 'arm\tpad\tip\tevents\tinstruction\n'
	for f in "$(root)"/trace/00162-*.log; do
	    name=$$(basename "$$f" .log)
	    IFS=- read -r tag arm pad <<<"$$name"
	    exe=$$arm/p$$pad/buster-cc
	    while read -r n ip; do
	        inst=-
	        if [[ $$ip != K ]]; then
	            [[ $$ip =~ ^[0-9a-f]{6}$$ ]]
	            inst=$$(objdump -d -Mintel --no-show-raw-insn --start-address="0x$$ip" --stop-address="$$((16#$$ip+16))" "$$exe" |
	                awk -v ip="$$ip:" '$$1==ip {$$1=""; print substr($$0,2)}')
	            test -n "$$inst"
	        fi
	        printf '%s\t%s\t%s\t%s\t%s\n' "$$arm" "$$pad" "$$ip" "$$n" "$$inst"
	    done < <(awk '$$1=="E" && $$2=="D"{print $$3}' "$$f" | sort | uniq -c)
	done
