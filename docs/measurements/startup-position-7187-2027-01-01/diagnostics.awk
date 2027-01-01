# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Review diagnostics. These summaries have no inputs to the decision rules.
function require(ok) { if (!ok) {print FILENAME,FNR,"diagnostic mismatch" >"/dev/stderr";exit 2} }
FNR==1 {
    pad=$6
    level=substr($4,2)
    holdout=FILENAME~/^records\/A/
}
holdout {
    if ($1==1) {
        floor_value=(level==2?137:(pad==0?80:79))
        bin=$2-floor_value
        require(bin>=0 && bin<=2)
        key=level SUBSEP pad
        low[key]=floor_value
        hist[key,bin]++
        sx[key]+=bin
        ss[key]+=bin*bin
    }
    next
}
$1==1 { head=$2; rest=0; later=0 }
$1~/^[0-9]+$/ && $1>1 { rest+=$2; later++ }
$1=="PARENT" { arm=$2; require(arm=="addopen" || arm=="execve") }
$1=="RUSAGE" {
    split($2,v,"=")
    split($4,w,"=")
    require(v[1]=="self_minflt" && w[1]=="child_minflt" && head+rest==w[2])
    n[pad,arm]++
    first[pad,arm]+=head
    ns[pad,arm]+=later
    other[pad,arm]+=rest
    self[pad,arm]+=v[2]
}
END {
    split("0 3168 3696 1584 3696",pads)
    print "level\tpad\tminimum\tn_min\tn_plus1\tn_plus2\tsample_variance" >"noise.tsv"
    print "pad\tread\tlists\tmean_self\tmean_first\tlater_children\tmean_later" >"transfer.tsv"
    split("addopen execve",arms)
    for (i=1;i<=5;i++) {
        p=pads[i]
        l=(i<=3?0:2)
        k=l SUBSEP p
        m=hist[k,0]+hist[k,1]+hist[k,2]
        require(m==39200)
        printf "%d\t%d\t%d\t%d\t%d\t%d\t%.6f\n",l,p,low[k],hist[k,0],hist[k,1],hist[k,2],(ss[k]-sx[k]^2/m)/(m-1) >"noise.tsv"
        if(i>3)continue
        for(j=1;j<=2;j++){
            a=arms[j]
            require(n[p,a]==1008 && ns[p,a]>0)
            printf "%d\t%s\t%d\t%.6f\t%.6f\t%d\t%.6f\n",p,a,n[p,a],self[p,a]/n[p,a],first[p,a]/n[p,a],ns[p,a],other[p,a]/ns[p,a] >"transfer.tsv"
        }
    }
}
