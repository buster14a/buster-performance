# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Independent pass over unsorted child logs. Compare each selected line to
# the pair table, then use a histogram to locate ranks without sorting.
BEGIN { OFS="\t" }
function fail() { print "audit failed", FILENAME, FNR > "/dev/stderr"; bad=1; exit 1 }
FILENAME=="pairs.tsv" {
    if(FNR==1) next
    i=$1 SUBSEP $3 SUBSEP $6
    if(i in copy) fail()
    copy[i]=$7; slot[i,"t6p"]=$8; slot[i,"t6s"]=$9
    value[i,"t6p"]=$10; value[i,"t6s"]=$11
    next
}
FILENAME=="blocks.tsv" {
    if(FNR==1) next
    j=$1 SUBSEP $3
    if(j in flag) fail()
    delta[j]=$9; center[j]=$6; flag[j]=$14; mean[j]=$15
    next
}
$1=="#" && $2=="block" {
    split(FILENAME,dir,"/"); label=dir[1]; pad=$6
    if(pad!=0 && pad!=1056) fail()
    j=label SUBSEP pad; index1=pad==0 ? 4 : 21
    if(seen[j]++ || !(j in flag)) fail()
    next
}
$1=="#" && $2=="slot" {
    k=4*$3+$4; arm=$6; c=(int(k/4)+k%4)%4
    a=arm=="t6p" ? 4 : arm=="t6s" ? 5 : 0
    if(a) {
        i=j SUBSEP k
        if(copy[i]!=c || $7!=c || slot[i,arm]!=$5) fail()
        if((substr("015243",$5+1,1)+int(k/4)+substr("0134",c+1,1))%6!=a) fail()
    }
    next
}
a && $1==index1 {
    if(taken[i,arm]++ || value[i,arm]!=$2 || $3!=0 || $4<=0) fail()
    if(size[pad] && size[pad]!=$4) fail()
    size[pad]=$4
    sum[j,a]+=$2; bin[j,a,$2]++; count++
}
END {
    if(bad || count!=3472 || length(seen)!=62 || length(copy)!=1736 || length(flag)!=62) fail()
    for(j in seen) {
        for(a=4;a<=5;a++) {
            n=0
            for(x=1;x<=100;x++) {
                if(!((j SUBSEP a SUBSEP x) in bin)) continue
                m=bin[j,a,x]
                if(n<14 && n+m>=14) lo=x
                if(n<15 && n+m>=15) hi=x
                n+=m
            }
            if(n!=28) fail()
            mid[a]=(lo+hi)/2
        }
        d=sum[j,5]-sum[j,4]
        if(delta[j]!=d || center[j]!=mid[5]-mid[4] || flag[j]!=(mid[5]>mid[4]) || mean[j]!=(d>=15)) fail()
    }
    print "file","pad","target_observations","object_bytes"
    print "00068.c",0,1736,size[0]
    print "00181.c",1056,1736,size[1056]
}
