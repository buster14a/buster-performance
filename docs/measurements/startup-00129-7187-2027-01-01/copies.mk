# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Independent cross-check of the four observed rows. Use the system numeric
# sort and group by inode slot first, then by program across all 28 launches.
SHELL := /bin/bash
.SHELLFLAGS := -euo pipefail -c
.ONESHELL:
export LC_ALL := C

.PHONY: copies
copies:
	@tmp=$$(mktemp -d)
	trap 'rm -rf -- "$$tmp"' EXIT
	awk 'BEGIN {OFS="\t"}
	     NR==FNR {if(FNR>1) {n[$$2]++; name[$$2,n[$$2]]=$$3} next}
	     /^# block/ {pad=$$6}
	     /^# slot/ {arm=$$6; copy=$$7}
	     /^[0-9]+\t/ {if(!name[pad,$$1] || $$3!=0)exit 1; print pad,name[pad,$$1],arm,copy,$$2}
	' prior.tsv raw/00-first-*.log > "$$tmp/observed"
	test "$$(wc -l <"$$tmp/observed")" = 560
	sort -k1,1n -k2,2 -k3,3 -k4,4n -k5,5n "$$tmp/observed" | awk '
	    NR%7==4 {if(!$$4)printf "%s\t%s\t%s",$$1,$$2,$$3; printf "\t%s",$$5; if($$4==3)printf "\n"}
	' > "$$tmp/split"
	sort -k1,1n -k2,2 -k3,3 -k5,5n "$$tmp/observed" | awk '
	    NR%28==1 {low=$$5}
	    NR%28==14 {a=$$5}
	    NR%28==15 {b=$$5}
	    NR%28==0 {printf "%d\t%d\t%d\t%d\t%.1f\n",low,a,b,$$5,(a+b)/2}
	' > "$$tmp/pooled"
	printf 'pad\tinput\tarm\tcopy0\tcopy1\tcopy2\tcopy3\tmin\tmiddle14\tmiddle15\tmax\tmedian\n'
	paste "$$tmp/split" "$$tmp/pooled" > "$$tmp/copies"
	test "$$(wc -l <"$$tmp/copies")" = 20
	awk -F '\t' 'NR==FNR {for(i=5;i<=9;i++) {if(FNR==1) arm[i]=$$i; else want[$$3,$$4,arm[i]]=$$i} next}
	    {key=$$1 SUBSEP $$2 SUBSEP $$3; if(NF!=12 || !(key in want) || seen[key]++ || $$12!=want[key])exit 1}
	' results.tsv "$$tmp/copies"
	cat "$$tmp/copies"
