# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Recount the two samples from integer ledgers, then check reported bounds.
function require(ok) {
    if (!ok) {
        print "failed audit",FILENAME,FNR,$0 > "/dev/stderr"
        bad=1
        exit 1
    }
}
function abs(x) { return x<0 ? -x : x }
function kl(p,q,    d) {
    d=p>0 ? p*log(p/q) : 0
    return d+(p<1 ? (1-p)*log((1-p)/(1-q)) : 0)
}
function bounds(n,b,e,p,l,u,kind,    r,z,q) {
    r=e/(n*b)
    require(n>0 && b>0 && e>=0 && e<=n*b && abs(p-r)<6e-9 && 0<=l && l<=p && p<=u && u<=1)
    if(kind=="Wilson") {
        z=1.959963984540054
        require(e%b==0)
        require(abs(n*(l-r)^2-z*z*l*(1-l))<0.000002)
        require(abs(n*(u-r)^2-z*z*u*(1-u))<0.000002)
    } else {
        require(kind=="Chernoff")
        # A rounded endpoint may be exactly 0 or 1. Bracket the root.
        q=l+6e-9
        if(q<r) require(n*kl(r,q)<log(40))
        q=l-6e-9
        if(q>0) require(n*kl(r,q)>log(40))
        q=u-6e-9
        if(q>r) require(n*kl(r,q)<log(40))
        q=u+6e-9
        if(q<1) require(n*kl(r,q)>log(40))
    }
}
BEGIN {
    split("t4p t4s t5p t5s t6p case any_pair",who)
    split("valid all",group)
}
FNR==1 { next }
FILENAME~/null.tsv$/ {
    require($2==($1=="A008" || $1=="A187"))
    for(a=1;a<=6;a++) {
        v=$(a+5)
        require(v==0 || v==1)
        flag[$1,$3,$4,$5,who[a]]=v
        for(g=1+$2;g<=2;g++) {
            if(v) {
                f[group[g],$3,$4,$5,who[a]]++
                if(!seen[$1,$5,who[a],g]++)
                    f[group[g],"all","all",$5,(a==6?"screen":who[a])]++
            }
        }
    }
    next
}
FILENAME~/k[0-9][0-9].tsv$/ {
    require($2==($1=="A008" || $1=="A187"))
    k=substr(FILENAME,length(FILENAME)-5,2)+0
    require(k==7 || k==14 || k==21 || k==28)
    b=($5=="clustered" ? 29-k : ($5=="even" ? (k==14?2:4) : (k==14?40116600:1184040)-(29-k)))
    if(k==28) b=1
    require($7==b)
    for(a=1;a<=7;a++) {
        v=$(a+7)
        require(v>=0 && v<=b && (a>5 || ($13<=v && v<=$14)))
        for(g=1+$2;g<=2;g++) {
            i=group[g] SUBSEP $3 SUBSEP $4 SUBSEP k SUBSEP $5 SUBSEP $6 SUBSEP who[a]
            masks[i]=b
            count[i]+=v
            total[i]++
            if(!flag[$1,$3,$4,$6,(a==7?"case":who[a])]) {
                passed[i]++
                cond[i]+=v
            }
        }
    }
    next
}
FILENAME~/false.tsv$/ {
    v=f[$1,$2,$3,$4,$5]+0
    if($4=="scan_gain") v=f[$1,$2,$3,"scan",$5]-f[$1,$2,$3,"mean",$5]
    require($6==($1=="valid"?198:200) && $7==1 && v==$8)
    bounds($6,$7,$8,$9,$10,$11,$12)
    rows++
    next
}
FILENAME~/guard.tsv$/ {
    bounds($5,$6,$7,$8,$9,$10,$11)
    rows++
    next
}
{
    i=$1 SUBSEP $2 SUBSEP $3 SUBSEP $4 SUBSEP $5 SUBSEP $6 SUBSEP $7
    if($6=="scan_gain") {
        i=$1 SUBSEP $2 SUBSEP $3 SUBSEP $4 SUBSEP $5 SUBSEP "mean" SUBSEP $7
        require($10==count[i]-count[$1,$2,$3,$4,$5,"scan",$7] && $8==total[i])
    } else if(FILENAME~/given-pass/) {
        require($8==passed[i] && $10==cond[i])
    } else {
        require($10==count[i] && $8==total[i])
    }
    require($9==masks[i])
    bounds($8,$9,$10,$11,$12,$13,$14)
    rows++
}
END {
    if(!bad) {
        require(rows==288+12+3360+2520)
        print "Recounted alarms and misses. Checked",rows,"intervals."
    }
}
