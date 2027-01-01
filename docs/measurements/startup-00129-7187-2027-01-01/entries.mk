# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Fresh diagnostic process. First hit at each entry, no fault counts.
SHELL := /bin/bash
.SHELLFLAGS := -euo pipefail -c
.ONESHELL:
export LC_ALL := C
.PHONY: entries collect
entries:
	bash tools/hold entries make --no-print-directory -sf entries.mk collect
collect:
	test -n "$$BUSTER_9700X_HELD"
	(cd bins && sha256sum --quiet -c ../build/frozen.sha256 -c ../build/trial.sha256)
	sha256sum --quiet -c sources.sha256
	gdb --version | head -1
	mkdir entries
	for pad in 1584 3696; do
	    for arm in t4p t4s t5p t5s; do
	        target=bins/$$arm/p$$pad/buster-cc
	        out=entries/$$arm-$$pad
	        # Every named function starting inside, or spanning into, the
	        # three owner windows. Also include private counterparts, both
	        # tile cores, and the callers that may be outside the windows.
	        nm -nS --defined-only "$$target" | awk '
	            NF==4 && $$3~/^[Tt]$$/ {
	                a=strtonum("0x"$$1); end=a+strtonum("0x"$$2)
	                if (a<0x6d0000 && end>0x6a0000 ||
	                    $$4~/wf_(un)?register_define|wf_pp_(define|undef)|wf_handle_directive|wf_(lex_tile|opt_seed_predefs|pp_seed_cli_predefs)|wf_materialize_baked_pp/) {
	                    if (!done[a]++) printf "%x %s\n",a,$$4
	                }
	            }' > "$$out.list"
	        {
	            echo 'set pagination off'
	            echo 'set confirm off'
	            echo 'set disable-randomization off'
	            echo 'set startup-with-shell off'
	            echo 'set debuginfod enabled off'
	            awk '{printf "tbreak *0x%s\ncommands\nsilent\nprintf \"HIT %%lx %%lx %s\\n\", $$pc, *(unsigned long*)$$rsp\ncontinue\nend\n",$$1,$$2}' "$$out.list"
	            echo run
	            echo 'printf "STATUS %d\n", $$_exitcode'
	        } > entries/commands
	        env -i PATH=/usr/bin:/bin LC_ALL=C SOURCE_DATE_EPOCH=1700000000 DEBUGINFOD_URLS='' \
	            gdb -nx -q -batch -x entries/commands --args "$$PWD/$$target" --wf-opt -O2 -w -c \
	            "$$PWD/wavefront-inputs/c-testsuite/tests/single-exec/00129.c" -o "$$PWD/entries/test.o" > entries/debug
	        test -s entries/test.o
	        unlink entries/test.o
	        { sha256sum "$$target"; wc -l < "$$out.list"; grep -E '^(HIT|STATUS)' entries/debug; } > "$$out.log"
	        grep -qx 'STATUS 0' "$$out.log"
	        grep -q '^HIT .*wf_lex_tile_core' "$$out.log"
	        sha256sum "$$out.log"
	    done
	done
	(cd bins && sha256sum --quiet -c ../build/frozen.sha256 -c ../build/trial.sha256)
	sha256sum --quiet -c sources.sha256
