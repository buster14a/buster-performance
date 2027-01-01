# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Fresh static report. Run from the verified directory with all 40 images.
SHELL := /bin/bash
.SHELLFLAGS := -euo pipefail -c
.ONESHELL:
export LC_ALL := C
dir := $(dir $(realpath $(lastword $(MAKEFILE_LIST))))
t4 := $(abspath $(dir)../../shared-lexer-readiness-7187-2027-01-01)
.PHONY: audit
audit:
	sha256sum --quiet -c "$(dir)frozen.sha256" -c "$(dir)trial.sha256" -c "$(dir)layout.sha256" -c unstripped.sha256
	cmp t6s/order.patch "$(dir)order.patch"
	tmp=$$(mktemp -d)
	trap 'rm -rf -- "$$tmp"' EXIT
	mkdir -p proof
	printf 'pad\ttext_end\tdriver_main\tlibc\tfunctions\tchanged_start\tchanged_window\tother_window_changes\tother_span_changes\tlexer\n' >proof/checks.tsv
	printf 'pad\tfunction\tt5s\tt6s\tsize\tselected\tentry_crossed\tend_crossed\n' >proof/crossings.tsv
	for pad in 0 528 1056 1584 2112 2640 3168 3696; do
	    for arm in t5s t6s; do
	        f=$$arm/p$$pad/buster-cc
	        readelf -Wl "$$f" >"$$tmp/$$arm.load"
	        readelf -WS "$$f" >"$$tmp/$$arm.sections"
	        nm -S --defined-only "$$f" | awk 'NF==4 && $$3~/^[Tt]$$/ {print $$4,substr($$1,11),substr($$2,9)}' | sort >"$$tmp/$$arm"
	        awk 'NR==FNR{need[$$1]=1;next} $$1 in need{print $$1}' "$(t4)/checks/static/t4s/linked.expected" "$$tmp/$$arm" |
	            cmp "$(t4)/checks/static/t4s/linked.expected" -
	        test "$$(grep -Ec '^(wf_lex_tile_core |_ZL16wf_lex_tile_coreP)' "$$tmp/$$arm")" = 1
	    done
	    cmp "$$tmp"/{t5s,t6s}.load
	    cmp "$$tmp"/{t5s,t6s}.sections
	    # .text_opt relocations may change, its function addresses must not.
	    text=$$(awk '$$2==".text"{print substr($$4,11),$$6}' "$$tmp/t6s.sections")
	    read -r start size <<<"$$text"
	    end=$$(printf '%x' "$$((16#$$start+16#$$size))")
	    driver=$$(awk '$$1=="wf_opt_driver_main"{print $$2}' "$$tmp/t6s")
	    libc=$$(awk '$$2==".text_libc"{print substr($$4,11)}' "$$tmp/t6s.sections")
	    [[ "$$driver" == 6d???? ]]
	    paste "$$tmp/t5s" "$$tmp/t6s" | awk -v pad="$$pad" -v end="$$end" -v driver="$$driver" -v libc="$$libc" '
	        function hex(x, i,v) {for(i=1;i<=length(x);i++)v=v*16+index("0123456789abcdef",substr(x,i,1))-1;return v}
	        NR==FNR {wanted[$$1]=1;next}
	        {
	            if(NF!=6 || $$1!=$$4 || $$3!=$$6) exit 1
	            n++
	            if($$2!=$$5) {
	                changed++
	                if(("x" $$2) >= ("x" end) || ("x" $$5) >= ("x" end))exit 1
	            }
	            entry=(substr($$2,1,2)!=substr($$5,1,2))
	            last=int((hex($$2)+hex($$3)-1)/65536)!=int((hex($$5)+hex($$6)-1)/65536)
	            if(entry || last){
	                crossed+=entry
	                hot=($$1 in wanted)
	                selected+=hot
	                other+=!hot
	                if(hot && (!entry || substr($$5,1,2)!="6d" || hex($$5)+hex($$6)>hex("6e0000")))exit 1
	                printf "%s\t%s\t%s\t%s\t%s\t%d\t%d\t%d\n",pad,$$1,$$2,$$5,$$3,hot,entry,last >>"proof/crossings.tsv"
	            }
	        }
	        END{
	            if (selected!=11 || !n || !libc)exit 1
	            printf "%s\t%s\t%s\t%s\t%d\t%d\t%d\t%d\t%d\t132\n",pad,end,driver,libc,n,changed,crossed,crossed-selected,other
	        }' t6s/hits-1584 - >>proof/checks.tsv
	done
	sha256sum t6s/order proof/*.tsv
