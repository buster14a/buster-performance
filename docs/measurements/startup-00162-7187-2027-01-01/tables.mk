# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Summarize the already checked, single focus block. Keep distinct row
# counts separate from the number of positive comparisons of controls.
SHELL := /bin/bash
.SHELLFLAGS := -euo pipefail -c
.ONESHELL:
export LC_ALL := C
.PHONY: tables
tables:
	@test -n "$(OUT)" && test -d "$(OUT)"
	awk -F '\t' -v out="$(OUT)" '
	    BEGIN {
	        OFS="\t"; controls=out "/controls.tsv"; totals=out "/totals.tsv"; increases=out "/increases.tsv"
	        print "level","control","lower","equal","higher","half","max_delta","sole_veto","separated" >controls
	        print "set","rows","any_veto","any_private","t4p","t4s","t5p","t5s","t6p","only_t6p" >totals
	        print "level","pad","input","prior_direct","conditionals","control","control_median","relink_median","delta","lower","equal","higher","highest_control_copy","lowest_relink_copy","sole_veto" >increases
	    }
	    function track(label, i) {
	        if(!rows[label])labels[++groups]=label
	        rows[label]++; veto[label]+=(loss>0)
	        private_loss[label]+=($$11>0 || $$13>0 || $$15>0)
	        sole[label]+=(loss==1 && $$15>0)
	        for(i=1;i<=5;i++)positive[label,i]+=($$(10+i)>0)
	    }
	    FILENAME=="focus.tsv" {
	        if(FNR>1){key=$$1 SUBSEP $$2 SUBSEP $$3; was[key]=$$4; cond[key]=$$5}
	        next
	    }
	    FILENAME=="checks/copies-01.tsv" {
	        if(FNR==1)next
	        key=$$2 SUBSEP $$3 SUBSEP $$4
	        low=high=$$6
	        for(i=7;i<=9;i++){if($$i<low)low=$$i; if($$i>high)high=$$i}
	        if($$5=="t7s")candidate[key]=low
	        else maximum[key,$$5]=high
	        next
	    }
	    FNR==1 {for(i=1;i<=5;i++)name[i]=$$(4+i); next}
	    {
	        key=$$2 SUBSEP $$3 SUBSEP $$4
	        if(!(key in was) || !(key in candidate) || $$1!=1 || seen[key]++)exit 1
	        loss=0; mode="-O" $$2
	        for(i=1;i<=5;i++)loss+=($$(10+i)>0)
	        if($$21!=(loss?"STOP":"PASS"))exit 1
	        track("all"); track(mode); track(mode "/pad-" $$3)
	        if(was[key])track("-O0/prior")
	        if(cond[key])track(mode "/conditional")
	        if($$2==0)track(was[key] ? (cond[key] ? "-O0/both" : "-O0/prior-only") : "-O0/conditional-only")
	        for(i=1;i<=5;i++){
	            k=$$2 SUBSEP i; delta=$$(10+i)
	            if(delta!=$$10-$$(4+i) || !((key SUBSEP name[i]) in maximum))exit 1
	            if(!(k in worst) || worst[k]<delta)worst[k]=delta
	            if(delta<0)lower[k]++
	            else if(delta==0)equal[k]++
	            else {
	                higher[k]++; half[k]+=(delta==0.5); alone[k]+=(loss==1)
	                separated[k]+=(maximum[key,name[i]]<candidate[key])
	                if(split($$(15+i),sign,"/")!=3 || sign[1]+sign[2]+sign[3]!=28)exit 1
	                print $$2,$$3,$$4,was[key],cond[key],name[i],$$(4+i),$$10,delta,sign[1],sign[2],sign[3],maximum[key,name[i]],candidate[key],(loss==1) >increases
	            }
	        }
	    }
	    END {
	        if(rows["all"]!=350 || length(was)!=350 || rows["-O0/prior"]!=72 || rows["-O0/both"]!=10)exit 1
	        for(g=1;g<=groups;g++){
	            v=labels[g]
	            print v,rows[v],veto[v],private_loss[v],positive[v,1],positive[v,2],positive[v,3],positive[v,4],positive[v,5],sole[v] >totals
	        }
	        for(l=0;l<=2;l+=2)for(i=1;i<=5;i++){
	            k=l SUBSEP i
	            printf "%s\t%s\t%d\t%d\t%d\t%d\t%.1f\t%d\t%d\n",l,name[i],lower[k],equal[k],higher[k],half[k],worst[k],alone[k],separated[k] >controls
	        }
	    }
	' focus.tsv checks/copies-01.tsv checks/block-01.tsv
