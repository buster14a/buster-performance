# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Offline only. Neither compiler under test is needed here.
SHELL := /bin/bash
.SHELLFLAGS := -euo pipefail -c
.ONESHELL:
.NOTPARALLEL:
export LC_ALL := C
.DEFAULT_GOAL := replay
root := $(CURDIR)
prior := ../startup-00129-7187-2027-01-01
t5 := ../directive-helpers-7187-2027-01-01
t4 := ../shared-lexer-readiness-7187-2027-01-01
stage := /home/david/buster-fast-bench/7187-neon-relink-01/run
flags := -std=c17 -O2 -Wall -Wextra -Werror $(CFLAGS)
.PHONY: freeze checks fixtures
freeze: checks fixtures
checks:
	@(cd "$(prior)" && sha256sum --quiet -c "$(root)/pins.sha256" -c SHA256SUMS)
	(cd "$(t5)" && sha256sum --quiet -c "$(root)/$(prior)/prior.sha256" -c SHA256SUMS -c pins.sha256)
	for f in build/{frozen,trial,layout}.sha256 probes.sha256 sources.sha256; do cmp "$$f" "$(prior)/$$f"; done
	awk -F '\t' 'NR==1 || $$1==0 && $$6>0' "$(t4)/tables/stability.tsv" | cmp direct.tsv -
	test "$$(wc -l <sources.sha256)" = 221
	cut -c67- sources.sha256 | cmp - <(printf 'wavefront-inputs/c-testsuite/tests/single-exec/%05d.c\n' {1..220}; echo int.c)
	printf 'int x;\n' | sha256sum | cut -c1-64 | cmp - <(tail -1 sources.sha256 | cut -c1-64)
	tmp=$$(mktemp -d)
	trap 'rm -rf -- "$$tmp"' EXIT
	cp direct.tsv conditional.tsv focus.tsv selection.mk "$$tmp"
	$(MAKE) --no-print-directory -sC "$$tmp" -f selection.mk lists prefix="$(stage)"
	cmp lists.sha256 "$$tmp/lists.sha256"
	$(MAKE) --no-print-directory -sC "$$tmp" -f "$(root)/build/order.mk" orders | cmp build/order.log -
	cmp "$$tmp/pair.patch" build/pair.patch
	tail -8 build/link.log | cmp build/private.sha256 -
	cat build/{frozen,trial,layout,private}.sha256 >"$$tmp/images"
	test "$$(cut -c1-64 "$$tmp/images" | sort -u | wc -l)" = 48
	cut -c67- "$$tmp/images" | sort | cmp - <(printf '%s\n' t{4,5,6}{p,s}/p{0,528,1056,1584,2112,2640,3168,3696}/buster-cc | sort)
	test "$$(wc -l <build/places.sha256)" = 12
	(cd "$(prior)/checks" && grep -v '  t6p-' "$(root)/build/places.sha256" | sha256sum --quiet -c -)
	awk -F '\t' '
	    NR==1 {next}
	    {p=int((NR-2)/2)*528; priv=NR%2
	     if($$1!=p || $$2!=(priv?"t6p":"t6s") || $$5!=2426 || $$6!=204 || $$7!=11 || $$8!=1+priv)exit 1
	     if(priv){if($$14!=digest || $$11<3 || $$3!="560000" || substr($$4,1,2)!="6f")exit 1}
	     else {if($$11!=0 || $$3!="540000" || substr($$4,1,2)!="6d")exit 1; digest=$$14}}
	    END{if(NR!=17)exit 1}
	' build/audit.tsv
	awk -F '\t' '
	    NR==FNR{want[$$1]=1;next}
	    FNR==1{next}
	    {if(seen[$$1,$$2,$$3]++)exit 1
	     if($$3 in want){
	         if(substr($$5,1,2)!=($$2=="t6s"?"6d":"6f") || substr($$4,1,2)==substr($$5,1,2))exit 1
	         direct++
	     }else if(sub(/^opt\//,"",$$3) && $$3 in want){
	         if($$2!="t6p" || $$5!~/^7[01]/)exit 1
	         if($$3~/^wf_(t1s_update_kind|t1s_lookup_ro|unregister_define)$$/){
	             if($$4!~/^7[78]/ || $$5!~/^71/)exit 1
	             moved++
	         }else if($$4""!=$$5"")exit 1
	         opt++
	     }}
	    END{if(direct!=176 || opt!=88 || moved!=24)exit 1}
	' "$$tmp/selected" build/sites.tsv
	grep -vE '  tools/(capture|decide)$$' checks/controller.sha256 |
	    sed -e 's@  tools/hold$$@  hold@' -e 's@  planned.sha256$$@  lists.sha256@' \
	        -e 's@  tools/places-script$$@  ../shared-lexer-7187-2027-01-01/tools/places@' | sha256sum --quiet -c -
	bash -n hold
	echo 'Verified the source pins, all 48 image identities, matched orders, placements and input lists.'

fixtures:
	@tmp=$$(mktemp -d)
	trap 'rm -rf -- "$$tmp"' EXIT
	for unit in capture decide test; do
	    $(CC) $(flags) "$$unit.c" -o "$$tmp/$$unit"
	done
	"$$tmp/test" >"$$tmp/fixtures"
	cut -f2-4 "$$tmp/fixtures" | sed -n '1,350p' | cmp - <(tail -n +2 focus.tsv | cut -f1-3)
	awk -F '\t' '
	    NF!=21 {exit 1}
	    NR<=3886 {
	        if($$21!="PASS" || $$5!=100 || $$10!=100)exit 1
	        if(NR>350){
	            b=int((NR-351)/221)+1; i=(NR-351)%221
	            if($$1!=b || $$2!=(b>8?2:0) || $$3!=((b-1)%8)*528 || $$4!=(i==220?"int.c":sprintf("%05d.c",i+1)))exit 1
	        }
	        next
	    }
	    {test=NR-3886
	     if($$21!=(test==6?"PASS":"STOP"))exit 1
	     for(a=1;a<=5;a++){
	         if($$(a+10)!=(test==6?-0.5:(test==a?0.5:0)))exit 1
	         if($$(a+15)!=(test==6?"14/14/0":(test==a?"0/14/14":"0/28/0")))exit 1
	     }}
	    END{if(NR!=3892)exit 1}
	' "$$tmp/fixtures"
	echo 'Passed 350 focus and 3,536 full synthetic mappings, five independent half-fault vetoes and a half-fault saving.'

include verify.mk
