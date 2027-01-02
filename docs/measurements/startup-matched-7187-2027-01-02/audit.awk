# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Independent pass over perf text, without using the C event classes. This
# checks the finding for these streams. It is not a filter in the recorder.
function check(ok,msg) {
    if(!ok) {
        print "cross-check",FILENAME,FNR,msg > "/dev/stderr"
        bad=1
        exit 2
    }
}
function hex(s,  h,v,j) {
    sub(/^0x/,"",s)
    check(s~/^[0-9a-f]+$/,"hex field")
    for(j=1;j<=length(s);j++) {
        h=index("0123456789abcdef",substr(s,j,1))-1
        v=16*v+h
    }
    check(v<9007199254740992,"address range")
    return v+0
}
function same(x,y) {return ("h" x)==("h" y)}
function bounds(   x) {
    split($7,x,/[[(]/)
    sub(/\)$/,"",x[3])
    lo=hex(x[2]); hi=lo+hex(x[3])
}
FILENAME~/sites.tsv$/ {
    if($1=="00162.c") {
        addr[$2,$3,$4]=$5
        ip[$2,$3,$4]=$11=="K"?"0":$11
        sec[$2,$3,$4]=$8
        if($8==".text") code[$2,$3,$4]=$13
        if($3==3168 || $3==3696) {
            # Compare across images at observed file-window resolution, with
            # exact BSS byte addresses and repeated events. At 3696 the one
            # fetch in window 580000 changes first reader and moves in time.
            if($3==3696 && $8==".text" && same($7,"580000")) {
                moved[$2]++
                move[$2]=$4 "/" $5 "/" $13
            } else {
                order[$2,$3]=order[$2,$3] "/" $8 "-" ($8==".bss"?$5:$7) "-" $13
            }
        }
    }
    next
}
FILENAME~/children.tsv$/ {
    if(FNR==1) next
    i=$1
    arm[i]=$4; pad[i]=$3; inode[i]=$6; child[i]=$8 "/" $8; parent[i]=$7 "/" $7
    check(!pids[$8]++ && $8!=$7 && $9==$10+1 && $11==1 && $12==1 && $13==1,"child")
    check($14==13 && $15==4 && $16==59 && $17==76 && $18==71 && !$21,"fixed split")
    count[i]=$10; stack[i]=$19; kernel[i]=$20
    next
}
FILENAME~/events.tsv$/ {
    if(FNR==1) next
    a=$1; k=$5
    check($2==pad[a] && $3==arm[a] && $4==int(a/4) && k==++records[a],"event order")
    ca[a,k]=$9; ci[a,k]=$12; cs[a,k]=$7; seq[a,k]=$8
    if($8) check(sec[$3,$2,$8]==$13,"fixed section")
    next
}
FILENAME~/pairs.tsv$/ {
    if(FNR==1) next
    x=$6; y=$7
    check(arm[x]=="t7s" && arm[y]==$3 && pad[x]==$2 && pad[y]==$2 && int(x/4)==$1 && int(y/4)==$1,"pair")
    check($10==count[x]-count[y] && $10==$23 && $23==stack[x]-stack[y] &&
          $21+$22==$23 && $22==kernel[x]-kernel[y] && $24==0,"pair split")
    for(j=11;j<=18;j++) check($j==0,"non-stack delta")
    pairs++
    next
}
FNR==1 {
    split(FILENAME,f,/[.\/]/)
    a=f[2]+0
    check(FILENAME==sprintf("raw/%03d.script",streams++),"stream order")
    n=0; fixed=0; variable=0; ks=0; libc=0; top=0; sb=0; se=0; state=0; maps=0
}
$5=="PERF_RECORD_MMAP2" {
    if($1=="fault-child" && $2==parent[a]) {
        if($NF=="/usr/lib/libc.so.6" && $(NF-1)=="r-xp") {
            bounds()
            libc=lo-hex($9)
        }
        if($NF=="//anon" && $7~/\(0x9000\)$/) {
            bounds()
            top=hi
        }
    }
    if($2==child[a]) {
        check(state==2,"map before exec")
        if($NF=="[stack]") { bounds(); sb=lo; se=hi }
        if($NF~/^\/dev\/shm\//) { check(inode[a]==$11,"inode"); maps++ }
    }
    next
}
/PERF_RECORD_FORK/ {check(state==0 && parent[a]==$2,"parent"); state=1; next}
/PERF_RECORD_COMM exec:/ && $2==child[a] { check(state==1 && n==2,"exec"); state=2; next }
/PERF_RECORD_EXIT/ && $2==child[a] {
    check(state==2 && maps==3 && fixed==76 && stack[a]==variable && kernel[a]==ks,"event reconciliation")
    check(n==records[a] && n==count[a],"sample total")
    state=3; exits++
    next
}
/PERF_RECORD_/ {next}
$2==child[a] {
    n++
    check(NF==11 && $5==1 && same($6,ca[a,n]) && same($9,ci[a,n]),"event identity")
    if(state==1) {
        if(n==1) check(cs[a,n]=="spawn" && hex($6)==top-8 && hex($9)-libc==hex("12072a"),"spawn")
        else check(n==2 && cs[a,n]=="execve" && same($6,$9) && hex($6)-libc==hex("e6e00"),"execve")
    } else {
        check(state==2 && sb>0,"boundary")
        if(hex($6)>=sb && hex($6)<se) {
            check(cs[a,n]=="stack" && seq[a,n]==0,"stack map")
            variable++
            ks+=($3=="K")
        } else {
            fixed++
            check(seq[a,n]==fixed && same($6,addr[arm[a],pad[a],fixed]) &&
                  same($9,ip[arm[a],pad[a],fixed]),"archived ordered address/IP")
            if((arm[a],pad[a],fixed) in code)
                check(cs[a,n]=="fetch" && index($10,code[arm[a],pad[a],fixed] "+")==1,"fetch symbol")
        }
    }
}
END {
    check(!bad && streams==112 && exits==112 && pairs==56,"incomplete")
    check(order["t7s",3168]==order["t5s",3168] && order["t7s",3696]==order["t4s",3696],"paired order")
    check(moved["t7s"]==1 && moved["t4s"]==1 &&
          move["t7s"]=="56/58fff0/wf_type_element" &&
          move["t4s"]=="68/5823c0/wf_note_late_name_warm","3696 first fetch")
    check(same(addr["t7s",3168,40],"6b8c80") && same(addr["t5s",3168,40],"6b91d0"),"3168 first fetch")
    print "Verified 8,512 fixed events (kernel IPs redacted), 112 task boundaries and 56 paired deltas."
}
