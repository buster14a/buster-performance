# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# On a host with GNU binutils, in the directory containing the four sets
# of executables. No program under test is executed.
SHELL := /bin/bash
.SHELLFLAGS := -euo pipefail -c
.ONESHELL:
export LC_ALL := C
where := $(dir $(realpath $(lastword $(MAKEFILE_LIST))))
pads := 0 528 1056 1584 2112 2640 3168 3696

.PHONY: calls
calls:
	@sha256sum --quiet -c "$(where)frozen.sha256" -c "$(where)trial.sha256"
	printf 'pad\tarm\tfile_bytes\tsection\tstart_hex\tbytes_hex\n' >sections.tsv
	printf 'pad\toptimizer_caller\tinstruction_hex\toperation\ttarget_hex\towner_function\n' >calls.tsv
	for pad in $(pads); do
	    for arm in t4p t4s t5p t5s; do
	        exe="$$arm/p$$pad/buster-cc"
	        size=$$(stat -c %s "$$exe")
	        readelf -WS "$$exe" |sed -E 's/^ *\[ *[0-9]+\] +//' | awk -v pad="$$pad" -v arm="$$arm" -v bytes="$$size" '
	            BEGIN{OFS="\t"}
	            $$1~/^[.](lexer_ro|cc_ro|dormant_ro|text|text_opt|text_libc)$$/ {print pad,arm,bytes,$$1,$$3,$$5; n++}
	            END{if(n!=6)exit 1}' >>sections.tsv
	    done
	    objdump -d --no-show-raw-insn -Mintel "t5s/p$$pad/buster-cc" | awk -v pad="$$pad" '
	        BEGIN{OFS="\t"}
	        NR==FNR{need["<"$$1">"]=1; next}
	        /^[[:xdigit:]]+ <.*>:$$/{caller=$$2; gsub(/<|>:/,"",caller)}
	        $$2~/^(call|j[a-z]+)$$/ && caller~/^_ZL/ && $$NF in need {
	            n=substr(caller,4)+0; caller_name=caller; sub(/^_ZL[0-9]+/,"",caller_name)
	            got[$$NF]=1; sub(/:$$/,"",$$1)
	            print pad,substr(caller_name,1,n),$$1,$$2,$$3,substr($$NF,2,length($$NF)-2)
	        }
	        END{for(x in need)if(!got[x])exit 1}' "$(where)shared.txt" - >>calls.tsv
	done
	echo "Verified optimizer branches to every new helper at all eight positions."
