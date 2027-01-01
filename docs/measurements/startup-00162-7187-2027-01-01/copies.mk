# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Independent arithmetic for one block. Extract by slot from the launcher
# streams, group by program/copy, sort with coreutils, then check every
# middle pair, sign count, difference and veto in the C reader's table.
SHELL := /bin/bash
.SHELLFLAGS := -euo pipefail -c
.ONESHELL:
export LC_ALL := C
.PHONY: copies
copies:
	@tmp=$$(mktemp -d)
	trap 'rm -rf -- "$$tmp"' EXIT
	id=$$(printf '%02d' "$(BLOCK)")
	panel=slice.tsv; count=5; arms=7
	if [[ $$id == 01 ]]; then panel=focus.tsv; count=350; arms=6; fi
	awk -v b="$(BLOCK)" '
	    BEGIN{OFS="\t"}
	    FNR==NR {
	        if(FNR>1){key=$$1 SUBSEP $$2; row[key,++n[key]]=$$3}
	        next
	    }
	    /^# block/ {
	        if($$3!=b)exit 1
	        level=substr($$4,2); pad=$$6; list=$$8; key=level SUBSEP pad; next
	    }
	    /^# slot/ {arm=$$6; copy=$$7; sample=4*$$3+$$4; next}
	    /^[0-9]+\t/ {
	        src=row[key,$$1]
	        if(!src || $$3!=0 || !$$2)exit 1
	        print b,level,pad,src,arm,copy,sample,$$2
	    }
	' "$$panel" raw/"$$id"-*.log >"$$tmp/all"
	test "$$(wc -l <"$$tmp/all")" = "$$((count*arms*28))"
	common=(-k1,1n -k2,2n -k3,3n -k4,4 -k5,5)
	sort "$${common[@]}" -k6,6n -k8,8n "$$tmp/all" | awk '
	    NR%7==4 {if(!$$6)printf "%s\t%s\t%s\t%s\t%s",$$1,$$2,$$3,$$4,$$5; printf "\t%s",$$8; if($$6==3)printf "\n"}
	' >"$$tmp/split"
	sort "$${common[@]}" -k8,8n "$$tmp/all" | awk '
	    NR%28==1 {low=$$8}
	    NR%28==14 {a=$$8}
	    NR%28==15 {b=$$8}
	    NR%28==0 {printf "%d\t%d\t%d\t%d\t%.1f\n",low,a,b,$$8,(a+b)/2}
	' >"$$tmp/pooled"
	paste "$$tmp/split" "$$tmp/pooled" >"$$tmp/copies"
	test "$$(wc -l <"$$tmp/copies")" = "$$((count*arms))"
	awk -F '\t' -v obs="$$tmp/all" -v copies="$$tmp/copies" -v count="$$count" -v arms="$$arms" '
	    {key=$$1 SUBSEP $$2 SUBSEP $$3 SUBSEP $$4}
	    FILENAME==obs {
	        if($$7<0 || $$7>=28 || seen[key,$$5,$$7]++ || ++percopy[key,$$5,$$6]>7 || $$6<0 || $$6>3)exit 1
	        value[key,$$5,$$7]=$$8; next
	    }
	    FILENAME==copies {
	        if(NF!=14 || have[key,$$5]++ || $$14!=($$11+$$12)/2)exit 1
	        median[key,$$5]=$$14; next
	    }
	    FNR==1 {for(i=5;i<=4+arms;i++)arm[i]=$$i;next}
	    {
	        if(NF!=15+arms || done[key]++)exit 1
	        verdict="PASS"
	        for(i=5;i<=4+arms;i++)if(!have[key,arm[i]] || median[key,arm[i]]!=$$i)exit 1
	        for(i=5;i<=9;i++){
	            delta=median[key,"t7s"]-median[key,arm[i]]
	            if(delta!=$$(i+arms))exit 1
	            if(delta>0)verdict="STOP"
	            lo=0; hi=0
	            for(k=0;k<28;k++){
	                if(!seen[key,"t7s",k] || !seen[key,arm[i],k])exit 1
	                d=value[key,"t7s",k]-value[key,arm[i],k]
	                lo+=(d<0); hi+=(d>0)
	            }
	            if(sprintf("%d/%d/%d",lo,28-lo-hi,hi)!=$$(i+arms+5))exit 1
	        }
	        if(!$$1 && $$4=="00129.c" && ($$10>138 || $$10>=$$5 || $$10>=$$7))verdict="STOP"
	        if(verdict!=$$NF)exit 1
	        rows++
	    }
	    END {if(rows!=count)exit 1}
	' "$$tmp/all" "$$tmp/copies" "checks/block-$$id.tsv"
	printf 'block\tlevel\tpad\tinput\tarm\tcopy0\tcopy1\tcopy2\tcopy3\tmin\tmiddle14\tmiddle15\tmax\tmedian\n'
	cat "$$tmp/copies"
