# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Fresh diagnostic process for 00162.c -O0. First hit at every entry in the
# 0x6a0000..0x6e0000 (shared) / 0x6c0000..0x700000 (private) direct region.
SHELL := /bin/bash
.SHELLFLAGS := -euo pipefail -c
.ONESHELL:
export LC_ALL := C
.PHONY: entries collect

entries:
	bash diag/hold entries-00162 make --no-print-directory -sf diag/entries00162.mk collect

collect:
	test "$$BUSTER_9700X_HELD" = 1
	test "$$(getconf PAGESIZE)" = 4096
	test "$$(cat /proc/sys/kernel/randomize_va_space)" = 2
	test "$$(awk '/^Cpus_allowed_list:/{print $$2}' /proc/self/status)" = 2
	(cd bins && sha256sum --quiet -c ../build/frozen.sha256 -c ../build/trial.sha256 -c ../build/layout.sha256 -c ../build/private.sha256)
	sha256sum --quiet -c sources.sha256
	gdb --version | head -1
	mkdir -p entries
	for pad in 0 3168 3696; do
	    for arm in t5s t6s t6p; do
	        target=bins/$$arm/p$$pad/buster-cc
	        out=entries/00162-$$arm-$$pad
	        lo=0x6a0000; hi=0x6e0000
	        if [[ $$arm == *p ]]; then lo=0x6c0000; hi=0x700000; fi
	        nm -nS --defined-only "$$target" | awk -v lo="$$lo" -v hi="$$hi" '
	            NF==4 && $$3~/^[Tt]$$/ {
	                a=strtonum("0x"$$1); end=a+strtonum("0x"$$2)
	                if (a<strtonum(hi) && end>strtonum(lo)) {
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
	            gdb -nx -q -batch -x entries/commands --args "$$PWD/$$target" -O0 -w -c \
	            "$$PWD/wavefront-inputs/c-testsuite/tests/single-exec/00162.c" -o "$$PWD/entries/test.o" > entries/debug
	        test -s entries/test.o
	        unlink entries/test.o
	        { sha256sum "$$target"; wc -l < "$$out.list"; grep -E '^(HIT|STATUS)' entries/debug; } > "$$out.log"
	        grep -qx 'STATUS 0' "$$out.log"
	        sha256sum "$$out.log"
	    done
	done
	rm -f entries/commands entries/debug entries/*.list
	(cd bins && sha256sum --quiet -c ../build/frozen.sha256 -c ../build/trial.sha256 -c ../build/layout.sha256 -c ../build/private.sha256)
	sha256sum --quiet -c sources.sha256
	echo "Postflight hashes verified"
