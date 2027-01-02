# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Compare the two ordered fixed sequences from the actual ELF and perf tables.
# Keep the token-table read and macro copy distinct even though both fault
# the same virtual page number in their respective programs.
BEGIN { FS=OFS="\t" }
function num(x, i,v) {
    sub(/^0x/,"",x)
    if(x !~ /^[0-9a-f]+$/) exit 1
    for(i=1;i<=length(x);i++) v=16*v+index("0123456789abcdef",substr(x,i,1))-1
    return v+0
}
FILENAME ~ /layout.tsv$/ && FNR>1 {
    text[$1,$2]=num($3); ro[$1,$2]=num($5); next
}
FILENAME ~ /events.tsv$/ && FNR>1 {
    expected[$2,$3]=$8; next
}
FILENAME ~ /fixed-sites.tsv$/ && FNR>1 {
    k=$1 SUBSEP $3
    if(++entries[k]!=$4) exit 1
    addr=num($9); page=int(addr/4096)*4096
    if(page!=num($10)) exit 1
    hits[k,page]++
    if(hits[k,page]==1) unique[k]++
    where=$8
    types[k,where]++
    if(page==num("432000")) {
        if(where!=".cc_ro" || $6!="data_ro" || ++swaps[k]!=1) exit 1
        swap_seq[k]=$4; swap_addr[k]=$9; swap_pc[k]=$15
        next
    }
    # Excluding the changed first touch, compare order, access type, offset
    # and faulting instruction. Use literal absolute addresses for ELF and BSS.
    if(where==".text") {
        if($6!="fetch" || addr!=num($14)) exit 1
        addr-=text[k]
    } else if(where==".cc_ro") {
        addr-=ro[k]
    } else if(where!=".bss" && where!="ELF") exit 1
    pc=($5=="K") ? 0 : num($14)-text[k]
    sig[k]=sig[k] "/" $5 ":" $6 ":" where ":" addr ":" pc ":" $15
}
END {
    print "pad","arm","faults","distinct_4K_pages","text_fetch","elf","cc_ro","bss","changed_seq","address","instruction","matching_other_sites"
    for(i=0;i<2;i++) {
        p=i?1056:0
        if(sig[p,"t6s"]!=sig[p,"t6p"]) exit 1
        for(j=0;j<2;j++) {
            a=j?"t6s":"t6p"; k=p SUBSEP a
            if(!entries[k] || entries[k]!=expected[k] || swaps[k]!=1) exit 1
            print p,a,entries[k],unique[k],types[k,".text"],types[k,"ELF"],types[k,".cc_ro"],types[k,".bss"], \
                  swap_seq[k],swap_addr[k],swap_pc[k],entries[k]-1
        }
    }
}
