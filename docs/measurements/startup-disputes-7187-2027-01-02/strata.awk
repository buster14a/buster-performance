# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Review the copy and order strata separately. Do not pool across cases or
# use 840 pairs as 840 independent estimates of uncertainty.
BEGIN { FS=OFS="\t" }
function add(set,id,kind,d,    j) {
    j=set SUBSEP id SUBSEP kind
    n[j]++; p[j]+=$10; s[j]+=$11
    less[j]+=(d<0); ties[j]+=(d==0); more[j]+=(d>0)
    hp[j,$10]++; hs[j,$11]++
}
function report(set,id,kind,base,weight,    j,m) {
    j=set SUBSEP id SUBSEP kind; m=n[j]
    if(m!=weight || m!=less[j]+ties[j]+more[j]) exit 1
    print set,id,kind,m,p[j],s[j],s[j]-p[j],sprintf("%.6f",(s[j]-p[j])/m),less[j],ties[j],more[j], \
        hp[j,base]+0,hp[j,base+1]+0,hp[j,base+2]+0,hs[j,base]+0,hs[j,base+1]+0,hs[j,base+2]+0
    if(hp[j,base]+hp[j,base+1]+hp[j,base+2]!=m || hs[j,base]+hs[j,base+1]+hs[j,base+2]!=m) exit 1
}
NR>1 {
    set=$1=="original" ? "original" : "untraced"
    id=$2
    if($11-$10!=$12 || $8==$9 || $7!=(int($6/4)+$6%4)%4) exit 1
    # Match the archived slot numbers, not only the relative order.
    if(set=="original"){ a[$6,id]=$8; b[$6,id]=$9 }
    if($8!=a[$6,id] || $9!=b[$6,id]) exit 1
    add(set,id,"all",$12)
    add(set,id,"copy-" $7,$12)
    add(set,id,($8<$9 ? "p-first" : "s-first"),$12)
}
END {
    if(NR!=1737) exit 1
    print "data","file","stratum","pairs","p_sum","s_sum","delta","mean_delta","lower","equal","higher", \
          "p_low","p_mid","p_high","s_low","s_mid","s_high"
    for(k=0;k<2;k++){
        set=k?"untraced":"original"; m=k?30:1
        for(i=0;i<2;i++){
            id=i?"00181.c":"00068.c"; base=i?27:56
            report(set,id,"all",base,28*m)
            for(c=0;c<4;c++) report(set,id,"copy-" c,base,7*m)
            report(set,id,"p-first",base,14*m)
            report(set,id,"s-first",base,14*m)
        }
    }
}
