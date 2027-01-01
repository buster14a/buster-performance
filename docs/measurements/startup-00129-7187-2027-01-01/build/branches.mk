# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Match direct control transfers from optimizer predefs and the directive path.
SHELL := /bin/bash
.SHELLFLAGS := -euo pipefail -c
.ONESHELL:
export LC_ALL := C
dir := $(dir $(realpath $(lastword $(MAKEFILE_LIST))))
.PHONY: branches
branches:
	@sha256sum --quiet -c "$(dir)frozen.sha256" -c "$(dir)trial.sha256" -c "$(dir)layout.sha256"
	printf 'arm\tpad\tsection\tcaller\tip\top\ttarget\tcallee\n'
	for arm in t4p t4s t5p t5s t6s; do
	    for pad in 1584 3696; do
	        objdump -dC --no-show-raw-insn -Mintel "$$arm/p$$pad/buster-cc" | awk -v arm="$$arm" -v pad="$$pad" '
	            /^Disassembly of section/ {sec=$$4; sub(/:$$/,"",sec)}
	            /^[0-9a-f]+ </{s=substr($$2,2); sub(/[>(].*/,"",s)}
	            $$2~/^(call|jmp)$$/ && $$3~/^[0-9a-f]+$$/ && $$4~/^<wf_/ {
	                t=substr($$4,2); sub(/[>(].*/,"",t)
	                if (s!=t && s~/^wf_(pp_seed_cli_predefs_cold|opt_seed_predefs_cold|pp_define_cstr_line_cold|register_define(_ex|_lazy)?|handle_directive|lex_hash_warm)$$/ &&
	                    t~/^wf_(opt_seed_predefs_cold|pp_define_cstr_line_cold|pp_undef_id|register_define(_ex|_lazy|_prehashed)?|unregister_define|handle_directive)$$/) {
	                    sub(/:$$/,"",$$1)
	                    printf "%s\t%s\t%s\t%s\t%s\t%s\t%s\t%s\n",arm,pad,sec,s,$$1,$$2,$$3,t
	                }
	            }'
	    done
	done
