# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Match programs only within the same case, cycle, rotation and copy.
SHELL := /bin/bash
.SHELLFLAGS := -euo pipefail -c
.ONESHELL:
export LC_ALL := C
.PHONY: pairs
pairs:
	@awk '
	    BEGIN {OFS="\t"; print "pad","input","program","reference","lower","equal","higher"}
	    NR==FNR {if(FNR>1){n[$$2]++; file[$$2,n[$$2]]=$$3; pad[++k]=$$2; row[k]=n[$$2]} next}
	    /^# block/ {p=$$6}
	    /^# slot/ {arm=$$6; r=$$3*4+$$4; if($$7!=($$3+$$4)%4)exit 1}
	    /^[0-9]+\t/ {if(seen[p,$$1,r,arm]++)exit 1; x[p,$$1,r,arm]=$$2}
	    function compare(p,u,a,b,   r,lo,hi) {
	        for(r=0;r<28;r++) {
	            if(!seen[p,u,r,a] || !seen[p,u,r,b])exit 1
	            lo+=(x[p,u,r,a]<x[p,u,r,b])
	            hi+=(x[p,u,r,a]>x[p,u,r,b])
	        }
	        print p,file[p,u],a,b,lo,28-lo-hi,hi
	    }
	    END {
	        for(i=1;i<=k;i++) {
	            compare(pad[i],row[i],"t4s","t4p")
	            compare(pad[i],row[i],"t5s","t5p")
	            compare(pad[i],row[i],"t5s","t4s")
	            compare(pad[i],row[i],"t6s","t5s")
	            compare(pad[i],row[i],"t6s","t5p")
	            compare(pad[i],row[i],"t6s","t4p")
	            compare(pad[i],row[i],"t6s","t4s")
	        }
	    }
	' prior.tsv raw/00-first-*.log
