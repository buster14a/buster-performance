# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Cross-check the joins between separately extracted files. User addresses
# are below 2^53 here. Parse hex explicitly, also with awk without strtonum.
function require(ok) {
    if (!ok) {
        print FILENAME, FNR, "trace mismatch", substr($0,1,118) >"/dev/stderr"
        bad=1
        exit 2
    }
}
function number(s,    i,a,d) {
    sub(/^0x/,"",s)
    require(s~/^[0-9a-f]+$/)
    a=0
    for(i=1;i<=length(s);i++) {
        d=index("0123456789abcdef",substr(s,i,1))-1
        a=16*a+d
    }
    require(a<9007199254740992)
    return a
}
BEGIN {
    split("FBL FLB BFL BLF LFB LBF",order)
}
FILENAME=="build/candidate.sha256" {
    split($2,path,"/")
    image[substr(path[2],2)]=$1
    next
}
FILENAME=="lists.sha256" { digest[$2]=$1; next }
FILENAME~/^lists\// {
    split(FILENAME,path,"/")
    n=split($1,file,"/")
    source[path[2],FNR]=file[n]
    next
}
FILENAME=="blocks-meta.txt" {
    if ($1=="===") {b=$2;blocks++}
    if ($1~/^block=/) {
        split($2,d,"=");pad=d[2]
        require($1=="block="b)
    }
    if ($1~/^copy=/) {
        require($4=="nlink=1" && $6=="sha256="image[pad] && !inode[$2,$3]++)
        copies[b,substr($1,6)]=substr($3,5)
        files++
    }
    if ($1~/^list=/) require($3=="sha256="digest[substr($1,6)])
    next
}
FILENAME~/^elf\// {
    if (FNR==1) next
    split(FILENAME,parts,/[.-]/)
    pad=substr(parts[2],2)
    if ($5~/A/ && $1~/^(\.text|\.cc_ro|\.bss|\.dormant_ro|\.rodata)$/) {
        lo[pad,$1]=number($2);hi[pad,$1]=number($2)+number($4)
    }
    next
}
FNR==1 { next }
FILENAME=="records/runs.tsv" {
    k=$1 SUBSEP $3 SUBSEP $6
    require(!run[k]++ && $1=="p"$2"_w"int($3/6) && $4==order[1+$3%6])
    require($5>=0 && $5<3 && $6==substr($4,$5+1,1))
    require($7=="a00c0"(($3%6+int($3/6))%4) && copies[$1,$7]==$8)
    list[k]=$6"0-"$2
    require($11==digest[list[k]] && $10==($6=="F"?1:($6=="B"?2:($2==3696?20:17))))
    require(!$14 && !$16 && !$17 && !$18 && $19==$9 && $20==$9 && $21==$9)
    length_list[k]=$9;launcher[k]=$12;expected[k]=$15;file[k]=$7
    runs++
    next
}
FILENAME~/\/children-/ {
    k=$1 SUBSEP $3 SUBSEP $6
    require(k in run && $7==file[k] && $8==++child[k] && source[list[k],$8]==$10)
    require($9==($10=="00162.c") && !$13 && $14>0 && $12==$15+1 && $16==1)
    require($17==1+($8==1) && $17==$18 && !$19 && $15==$17+$20)
    sum[k]+=$12;pid[k,$8]=$11;pre[k,$8]=$17
    if ($9) {
        require(!target[k]++)
        require($23==($2==0?14:13) && $24==4 && $25==59 && !$26 && !$29)
        at[k]=$8;nt[k]=$15;var[k]=$27+$28
        require(var[k]<=2)
    }
    children++
    next
}
FILENAME~/\/target-mmaps-/ {
    k=$1 SUBSEP $3 SUBSEP $4
    require(k in run && $6==($5=="launcher"?launcher[k]:pid[k,at[k]]))
    if ($5=="launcher" && $11=="/usr/lib/libc.so.6" && $10=="r-xp") {
        base[k]=number($7)-number($9)
        require(number($9)<=number("e6e00") && number($9)+number($8)>number("12072a"))
    }
    if ($5=="launcher" && $11=="//anon" && $8=="0x9000" && $10=="rw-p") {
        j=++clones[k]
        sp[k,j]=number($7)+number($8)-8
    }
    if ($5=="target" && $11=="[stack]") {
        bottom[k]=number($7); top[k]=bottom[k]+number($8)
    }
    next
}
FILENAME~/\/preexec-/ {
    k=$1 SUBSEP $3 SUBSEP $4
    require(k in run && pid[k,$5]==$8 && $9==++ne[k,$5] && $10=="U")
    require($6==($5==at[k]) && source[list[k],$5]==$7)
    if ($9==1) {
        require(number($11)==sp[k,$5] && number($12)==base[k]+number("12072a"))
        pushes++
    } else {
        require($5==1 && $9==2 && number($11)==number($12))
        require(number($11)==base[k]+number("e6e00") && $15=="execve+0x0")
        entries++
    }
    pre_pair[k,$5,$9]=$11"/"$12
    next
}
FILENAME~/\/target-events-/ {
    k=$1 SUBSEP $3 SUBSEP $4
    require(k in run && $5==at[k] && $6==++events[k])
    if ($6<=pre[k,$5]) {
        require($7=="P" && $11"/"$12==pre_pair[k,$5,$6])
        next
    }
    require($7=="E" && ($8!="K" || ($12=="0" && $14=="[kernel.kallsyms]")))
    addr=number($11)
    if ($9~/^var_stack_/) {
        require($10=="[stack]" && addr>=bottom[k] && addr<top[k])
        stack[k]++
    } else {
        require($9~/^fixed_/)
        if ($10=="ELF") require($11=="400040")
        else require(addr>=lo[$2,$10] && addr<hi[$2,$10])
        i=++fixed[k]
        signature=$8"/"$9"/"$10"/"$11"/"$12"/"$15
        if (($2,i) in site) require(site[$2,i]==signature)
        site[$2,i]=signature
    }
    next
}
END {
    if (bad) exit 2
    require(blocks==12 && files==48 && runs==216 && children==5472 && pushes==5472 && entries==216)
    for (k in run) {
        require(target[k]==1 && sum[k]==expected[k] && child[k]==length_list[k])
        require(clones[k]==child[k] && events[k]==nt[k] && stack[k]+0==var[k])
        require(fixed[k]+stack[k]+pre[k,at[k]]==events[k])
        for (i=1;i<=child[k];i++) require(ne[k,i]==pre[k,i])
    }
    print "Matched 48 inodes, 216 lists, 5,472 stack pushes, 216 execve entries and all target mappings."
}
