# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Recount the observed distribution of the five-case block's three direct
# rows in the *original* six-program run, indexed by its own source lists.
.PHONY: history
history:
	@cd "$(prior)"
	sha256sum --quiet -c checks/block-00.sha256
	awk '
	    BEGIN {OFS="\t"}
	    FNR==NR {
	        if(FNR>1 && $$1==0)src[$$2,++seen[$$2]]=$$3
	        next
	    }
	    /^# block/ {p=$$6; next}
	    /^# slot/ {arm=$$6; next}
	    /^[0-9]+\t/ && src[p,$$1]=="00162.c" {
	        if($$3 || $$2<78 || $$2>81)exit 1
	        counts[p,arm,$$2]++
	    }
	    END {
	        split("0 3168 3696",pad," "); split("t4p t4s t5p t5s t6p t6s",names," ")
	        print "pad","arm","n78","n79","n80","n81","middle14","middle15"
	        for(i=1;i<=3;i++)for(j=1;j<=6;j++){
	            p=pad[i]; a=names[j]; n=0
	            for(k=78;k<=81;k++)for(r=0;r<counts[p,a,k];r++)v[++n]=k
	            if(n!=28)exit 1
	            print p,a,counts[p,a,78]+0,counts[p,a,79]+0,counts[p,a,80]+0,counts[p,a,81]+0,v[14],v[15]
	        }
	    }
	' focus.tsv raw/00-f0-{0,3168,3696}.log
