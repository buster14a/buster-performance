# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Reproduce the discarded interface on the build host after verify-images.
# Build and inspect only the direct object. Never invoke a trial executable.
source_dir := $(dir $(realpath $(lastword $(MAKEFILE_LIST))))
.DEFAULT_GOAL := rejected
include $(source_dir)../build/experiment.mk

.PHONY: rejected
rejected: | verify-inputs
	sha256sum --quiet -c "$(here)frozen.sha256" -c "$(here)trial.sha256"
	mkdir rejected
	cp -a src rejected/
	cd rejected && patch -sp1 --fuzz=0 <"$(source_dir)eleven.patch"
	cd rejected && clang $(host) $(direct) -DBUSTER_WF_LEX_OWNER=1 -DBUSTER_WF_HOT_PAD_BYTES=0 -Isrc -c $(app)/cc.c -o cc.o
	llvm-objdump -dr --no-show-raw-insn -Mintel rejected/cc.o | awk '\
	    /^[0-9a-f]+ <.+>:/ {name=$$2; gsub(/<|>:/,"",name)} \
	    /R_X86_64_.*[.]bss[.]wf_cc_front/ {x[name]++} \
	    END {for(s in x)print s,x[s]}' | sort >rejected/fixed
	test "$$(wc -l <rejected/fixed)" = 1425
	awk 'NR==FNR{found[$$1]=1;next} !($$1 in found){print $$3,$$4}' rejected/fixed "$(t4)/checks/static/t4s/refs.tsv" >rejected/missing
	sed -n '/^Missing functions/,/^Shared entry points/{/^wf_/p;}' "$(source_dir)eleven.log" | cmp rejected/missing -
	cat rejected/missing
