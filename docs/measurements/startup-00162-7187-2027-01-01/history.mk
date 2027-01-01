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

# Position is a clue about absolute levels, never a correction to a count.
.PHONY: positions distribution
positions:
	@sha256sum --quiet -c checks/prior-tables.sha256
	cat ../shared-lexer-readiness-7187-2027-01-01/build/t4{p,s}.sha256 | cmp - build/frozen.sha256
	awk '
	    BEGIN {OFS="\t"}
	    FNR==1 {next}
	    NR==FNR {
	        key=$$1 SUBSEP $$2 SUBSEP $$3
	        v[key,0]=$$4; v[key,1]=$$5
	        next
	    }
	    {
	        key=$$2 SUBSEP $$3 SUBSEP $$4
	        first=(++idx[$$2,$$3]==1)
	        for(i=0;i<2;i++){
	            if(!((key SUBSEP i) in v))exit 1
	            d=2*($$(5+i)-v[key,i])
	            if(d < -2 || d>4 || d!=int(d))exit 1
	            n[$$2,first,d]++; count++
	        }
	    }
	    END {
	        if(count!=700)exit 1
	        print "level","list_position","minus_1","minus_0.5","tie","plus_0.5","plus_1","plus_1.5","plus_2"
	        for(m=0;m<=2;m+=2)for(f=1;f>=0;f--){
	            printf "%s\t%s",m,(f?"first":"later")
	            for(d=-2;d<=4;d++)printf "\t%d",n[m,f,d]
	            printf "\n"
	        }
	    }
	' ../shared-lexer-readiness-7187-2027-01-01/tables/stability.tsv "$(prior)/checks/block-00.tsv"

distribution:
	@awk '
	    BEGIN {OFS="\t"; print "level","pad","arm","min","n_min","n_min_plus_1","n_min_plus_2","lower_vs_parent","equal_vs_parent","higher_vs_parent"}
	    /^# block/{level=substr($$4,2); pad=$$6; delete x; delete seen; delete min}
	    /^# slot/{arm=$$6; sample=4*$$3+$$4}
	    /^1\t/ {
	        if(seen[arm,sample]++)exit 1
	        x[arm,sample]=$$2
	        if(!(arm in min) || $$2<min[arm])min[arm]=$$2
	    }
	    /^# end/ {
	        split("t4p t4s t5p t5s t6p t6s t7s",arms," ")
	        for(i=1;i<=7;i++){
	            a=arms[i]; low=high=0; delete c
	            for(s=0;s<28;s++){
	                if(!seen[a,s] || !seen["t6s",s])exit 1
	                c[x[a,s]-min[a]]++
	                low+=x[a,s]<x["t6s",s]; high+=x[a,s]>x["t6s",s]
	            }
	            if(c[0]+c[1]+c[2]!=28)exit 1
	            print level,pad,a,min[a],c[0]+0,c[1]+0,c[2]+0,low,28-low-high,high
	        }
	    }
	' raw/00-*.log
