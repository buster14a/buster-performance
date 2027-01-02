# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Independent raw-text check. Recover the child from FORK rather than
# executable names. Tie the target to the original schedule in pairs.tsv.
function die(msg) {
    print file, "child", pos, msg, $0 >"/dev/stderr"; bad=1; exit 1
}
function hex(s,   i,n,v) {
    sub(/^0x/,"",s)
    if(s!~/^[0-9a-f]+$/) die("bad hex")
    n=0
    for(i=1;i<=length(s);i++) {
        v=index("0123456789abcdef",substr(s,i,1))-1
        n=16*n+v
    }
    return n
}
function reset_child() {
    entered=spawn=wrapper=fixed=stk=stack_start=stack_end=0
    sig=""
}
BEGIN { OFS="\t" }
$1=="original" {
    index1[$3]=$4; size[$3]=$5; c[$3,$6]=$7
    first[$3,$6]=$8<$9 ? "t6p" : "t6s"
    next
}
$1=="STREAM" {
    file=$2; pad=$3+0; r=$4+0; arm=$5; order=$6+0
    if(child || !((pad SUBSEP r) in c) || done[pad,r,arm]++) die("schedule")
    if((arm==first[pad,r])!=(order==0)) die("pair order")
    exe=sprintf("a%02dc%02d",arm=="t6p"?4:5,c[pad,r])
    pos=0; launches++
    next
}
$1=="WAIT" { if($2!=pos+1 || $4!=0 || $5<=0) die("receipt"); wait4[++pos]=$3; next }
$1=="EVENTS" { if(pos!=size[pad]) die("list length"); pos=0; next }
$1=="ENDSTREAM" { if(pos!=size[pad] || child) die("missing child"); next }
/PERF_RECORD_LOST/ { die("lost") }
/PERF_RECORD_FORK\(/ {
    if(child || $1!="fault-child") die("fork")
    split($4,x,/[(:)]/)
    child=x[2] "/" x[3]
    if(x[2]!=x[3] || x[6] "/" x[7]!=$2) die("fork parent")
    pos++
    reset_child()
    next
}
$2!=child { next }
/PERF_RECORD_COMM exec:/ {
    if(entered++ || $1!=exe || $7!=exe ":" child) die("exec")
    next
}
/PERF_RECORD_MMAP2/ {
    if($NF=="[stack]") {
        split($7,x,/[\[()]/)
        stack_start=hex(x[2]); stack_end=stack_start+hex(x[3])
    }
    next
}
/PERF_RECORD_EXIT/ {
    if(!entered || !stack_start || spawn!=1 || wrapper!=(pos==1)) die("pre-exec")
    gap=wait4[pos]-spawn-wrapper-fixed-stk
    if(gap!=1) die("counter gap")
    if(pos==index1[pad]) {
        if(!fixed || stk>2) die("unexpected target")
        if((pad SUBSEP arm) in ref && ref[pad,arm]!=sig) die("unstable sites")
        ref[pad,arm]=sig
        nfixed[pad,arm]=fixed
        n[pad,arm]++
        cnt[pad,arm,stk]++
        stack_total[pad,arm]+=stk
        target_total[pad,arm]+=wait4[pos]
    }
    children++; entry+=wrapper
    child=""
    next
}
{
    if($5!=1 || NF!=11) die("sample")
    if(!entered) {
        if($11=="(/usr/lib/libc.so.6+0x12072a)" && $8~/^\(\/\/anon/) spawn++
        else if($11=="(/usr/lib/libc.so.6+0xe6e00)" && $8==$11 && $9""==$6"" && $10=="execve+0x0") wrapper++
        else die("pre-exec sample")
    } else if(hex($6)>=stack_start && hex($6)<stack_end) {
        if($8!~/^\(\[stack\]/) die("unlabelled stack")
        stk++
    } else {
        if(pos==index1[pad] && (hex($6)<4194304 || hex($6)>=hex("1562044c"))) die("outside image")
        sig=sig "/" $3 ":" $6 ":" $9 ":" $10
        fixed++
    }
}
END {
    if(bad || launches!=112 || children!=2912 || entry!=112) exit 1
    print "file","pad","arm","launches","spawn_each","execve_each","gap_each","fixed_each","stack_0","stack_1","stack_2","stack_sum","wait4_sum"
    for(i=0;i<2;i++) for(j=0;j<2;j++) {
        pad=i?1056:0; arm=j?"t6s":"t6p"
        if(n[pad,arm]!=28) exit 1
        print (i?"00181.c":"00068.c"),pad,arm,n[pad,arm],1,0,1,nfixed[pad,arm],cnt[pad,arm,0]+0,cnt[pad,arm,1]+0,cnt[pad,arm,2]+0,stack_total[pad,arm],target_total[pad,arm]
    }
}
