# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Adapted from the startup-00129 record. Match numeric addresses to exact containing symbols. No nearest-symbol guesses.
SHELL := /bin/bash
.SHELLFLAGS := -euo pipefail -c
.ONESHELL:
export LC_ALL := C
dir := $(dir $(realpath $(lastword $(MAKEFILE_LIST))))
r := $(abspath $(dir)..)
.PHONY: sites
sites:
	@sha256sum --quiet -c "$(dir)frozen.sha256" -c "$(dir)trial.sha256" -c "$(dir)layout.sha256" -c "$(dir)private.sha256" -c "$(dir)candidate.sha256"
	tmp=$$(mktemp -d)
	trap 'rm -rf -- "$$tmp"' EXIT
	printf 'input\tarm\tpad\tseq\taddress\tpage\twindow\tsection\tfile_offset\tdata_symbol\tip\tip_section\tfunction\toffset\n'
	for tag in 00162 00129; do
	    if [[ $$tag == 00162 ]]; then
	        arms=(t4p t4s t5p t5s t6p t6s t7s); pads=(0 3168 3696)
	    else
	        arms=(t6s t7s); pads=(1584 3168 3696)
	    fi
	    for arm in "$${arms[@]}"; do
	    for pad in "$${pads[@]}"; do
	        f=$$arm/p$$pad/buster-cc
	        readelf -WS "$$f" | sed -nE 's/^[ ]*\[ *[0-9]+\] +/S /p' | awk '$$8~/A/{print $$1,$$2,$$4,$$5,$$6}' >"$$tmp/ranges"
	        nm -SnC --defined-only "$$f" | awk 'NF>=4 && $$3~/^[TtrbB]$$/ {
	            sub(/\(.*/,"",$$4); print "N",$$4,$$1,$$2
	        }' >>"$$tmp/ranges"
	        awk -v tag="$$tag" -v arm="$$arm" -v pad="$$pad" '
	            function hex(x, i,v) {for(i=1;i<=length(x);i++)v=v*16+index("0123456789abcdef",substr(x,i,1))-1;return v}
	            function section(a, i) {
	                for (i=1;i<=n;i++) if (a>=s[i] && a<s[i]+len[i])return i
	                if (a==4194368) return 0
	                exit 2
	            }
	            function symbol(a, i) {
	                for (i=1;i<=m;i++) if (a>=start[i] && a<start[i]+size[i])return i
	                return 0
	            }
	            BEGIN {sec[0]="ELF";name[0]="-";s[0]=4194304}
	            $$1=="S" {sec[++n]=$$2;s[n]=hex($$3);off[n]=hex($$4);len[n]=hex($$5);next}
	            $$1=="N" {name[++m]=$$2;start[m]=hex($$3);size[m]=hex($$4);next}
	            $$1=="E" && $$2!="D" {
	                a=hex($$2); ip=$$3=="K"?0:hex($$3); b=section(a)
	                pos=sec[b]==".bss" ? "-" : sprintf("%x",a-s[b]+off[b])
	                fn=ip?symbol(ip):0; obj=ip==a ? 0 : symbol(a)
	                if (ip && !fn)exit 2
	                printf "%s.c\t%s\t%s\t%d\t%s\t%x\t%x\t%s\t%s\t%s\t%s\t%s\t%s\t%s\n",
	                    tag,arm,pad,++idx,$$2,int(a/4096)*4096,int(a/65536)*65536,sec[b],pos,name[obj],$$3,
	                    ip?sec[section(ip)]:"kernel",name[fn],ip?sprintf("%x",ip-start[fn]):"-"
	            }
	            /^# events/{exit}
	            END{if(idx<50)exit 1}
	        ' "$$tmp/ranges" "$(r)/trace/$$tag-$$arm-$$pad.log"
	    done
	    done
	done
