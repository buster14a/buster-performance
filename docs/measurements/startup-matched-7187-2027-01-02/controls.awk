# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Historical measurements only. The caller first validates all 216 diagnostic
# launches against their archived sites and executable digests with trace.c.
function need(ok) { if (!ok) { bad=1; exit 2 } }
function median(a, v, r, mid) {
    for(v=0;v<=200;v++) {
        old=r
        r+=freq[a,v]
        if (old<14 && r>=14) mid+=v
        if (old<15 && r>=15) mid+=v
    }
    need(r==28)
    return mid/2
}
BEGIN {
    OFS="\t"
    print "level","pad","candidate","control","median_x","median_y","sum_x","sum_y","delta","median_flag","mean_flag","fixed_x","fixed_y","text_x","text_y","skip_ip_x"
}
FILENAME~/sites.tsv$/ && $1=="00162.c" {
    if($13=="wf_warp_inactive_if") {
        need($5==$11 && $8==".text" && $14==0)
        skip[$2,$3]=$5
    }
    # Keep ordered sections and file windows plus exact repeated BSS addresses.
    if(!($2=="t6s" && $3!=0 && $13=="wf_warp_inactive_if"))
        sites[$2,$3]=sites[$2,$3] "/" $8 "-" ($8==".bss" ? $5 : $7)
    next
}
FILENAME~/events.tsv$/ && $1=="00162.c" {
    want=13+($2=="t6s" || $2=="t6p" || $3==0)
    need($9==want && $12==want && $13==4 && $14==59 && $5==$6+1 && $8==2)
    n[$2,$3]++
    text[$2,$3]=$9
    fixed[$2,$3]=$12+$13+$14
    next
}
function pair(x,y, m1,m2,d) {
    m1=median(x); m2=median(y); d=sum[x]-sum[y]
    if(level==0) {
        need(n[x,pad]==8 && n[y,pad]==8)
        need(fixed[x,pad]-fixed[y,pad]==(pad!=0))
        need(sites[x,pad]==sites["t7s",pad])
        need((m1>m2)==(pad!=0) && (d>14)==(pad!=0))
        need(("x" skip[x,pad])==("x" (pad==0?"6cdef0":(pad==3168?"6ced90":"6cf120"))))
        print level,pad,x,y,m1,m2,sum[x],sum[y],d,(m1>m2?1:0),(d>14?1:0),fixed[x,pad],fixed[y,pad],text[x,pad],text[y,pad],skip[x,pad]
    } else {
        need(m1==138 && m2==139 && m1<m2)
        print level,pad,x,y,m1,m2,sum[x],sum[y],d,0,0,"-","-","-","-","-"
    }
}
/^# block / { level=substr($4,2)+0; pad=$6+0; delete freq; delete sum }
/^# slot / { a=$6; need(getline==1 && $1==1 && $3==0); freq[a,$2]++; sum[a]+=$2 }
/^# end / {
    if(level==0) {
        pair("t6s","t7s")
        pair("t6s","t5s")
        if(pad==3696) pair("t6s","t4s")
    } else {
        pair("t7s","t4p")
        pair("t7s","t5p")
    }
    blocks++
}
END { need(!bad && blocks==5) }
