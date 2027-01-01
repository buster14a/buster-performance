# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# First visit to four specific operands, even if an earlier access already
# paid for their window. Operands are from the disassembled links.
SHELL := /bin/bash
.SHELLFLAGS := -euo pipefail -c
.ONESHELL:
export LC_ALL := C
.PHONY: reads operands
reads:
	bash tools/hold reads make --no-print-directory -sf reads.mk operands
operands:
	test -n "$$BUSTER_9700X_HELD"
	(cd bins && sha256sum --quiet -c ../build/trial.sha256)
	sha256sum --quiet -c sources.sha256
	mkdir reads
	for pad in 1584 3696; do
	    for arm in t5p t5s; do
	        target=bins/$$arm/p$$pad/buster-cc
	        out=reads/$$arm-$$pad
	        if test $$arm = t5p; then
	            ips=(0x6fe094 0x747cc1 0x763709 0x7b0eef)
	            args=('0x482300' '$$rax+12' '$$rax*8+0x492d38' '$$rax+0x4a0e24')
	        else
	            ips=(0x6de004 0x729f0e 0x740b79 0x7784df)
	            args=('0x46c340' '$$rax+12' '$$rax*8+0x47d510' '$$rax+0x48b84c')
	        fi
	        {
	            echo 'set pagination off'
	            echo 'set disable-randomization off'
	            echo 'set startup-with-shell off'
	            echo 'set debuginfod enabled off'
	            echo 'set disassembly-flavor intel'
	            for i in 0 1 2 3; do
	                printf 'tbreak *0x%x\n' "$$((ips[i]+pad-1584))"
	                echo commands
	                echo silent
	                echo 'x/i $$pc'
	                printf 'printf "READ %%lx %%lx\\n", $$pc, (unsigned long)(%s)\n' "$${args[i]}"
	                if test $$i = 0; then echo 'p/x $$k1'; fi
	                echo continue
	                echo end
	            done
	            echo run
	            echo 'printf "STATUS %d\n", $$_exitcode'
	        } > reads/commands
	        env -i PATH=/usr/bin:/bin LC_ALL=C SOURCE_DATE_EPOCH=1700000000 DEBUGINFOD_URLS='' \
	            gdb -nx -q -batch -x reads/commands --args "$$PWD/$$target" --wf-opt -O2 -w -c \
	            "$$PWD/wavefront-inputs/c-testsuite/tests/single-exec/00129.c" -o "$$PWD/reads/test.o" > reads/debug
	        test -s reads/test.o
	        unlink reads/test.o
	        { sha256sum "$$target"; grep -E '^(=>|READ|STATUS|\$$[0-9])' reads/debug; } > "$$out.log"
	        grep -qx 'STATUS 0' "$$out.log"
	        sha256sum "$$out.log"
	    done
	done
	(cd bins && sha256sum --quiet -c ../build/trial.sha256)
	sha256sum --quiet -c sources.sha256
