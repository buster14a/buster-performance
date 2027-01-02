# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# All contrasts use t7s minus the control in the same round and placement.
function require(ok) { if(!ok) {print "pair error",FILENAME,FNR >"/dev/stderr";exit 2} }
function count_group(key) {
    n[key]++
    x[key]+=wait4[c]
    y[key]+=wait4[b]
    sx[key]+=stack[c]
    sy[key]+=stack[b]
    lower[key]+=delta<0
    equal[key]+=delta==0
    higher[key]+=delta>0
}
function report(p,g, key) {
    key=p "-" g
    require(n[key]==(g=="all"?28:(g~/^copy/?7:14)))
    print p,g,n[key],x[key],y[key],x[key]-y[key],sprintf("%.6f",(x[key]-y[key])/n[key]),
          sx[key],sy[key],lower[key]+0,equal[key]+0,higher[key]+0 > "tables/summary.tsv"
}
BEGIN {
    OFS="\t"
    print "round","pad","control","copy","first","x_index","y_index","x_wait4","y_wait4","delta",
          "d_text","d_ro","d_bss","d_compiler","d_spawn","d_execve","d_launcher","d_gap",
          "x_stack","y_stack","d_stack_user","d_stack_kernel","d_stack","d_unknown"
    print "pad","group","pairs","x_wait4","y_wait4","delta","delta_mean","x_stack","y_stack",
          "lower","equal","higher" > "tables/summary.tsv"
}
NR==1 {next}
{
    i=NR-2
    require($1==i && $2==int(i/4) && $3==(i%4<2?3168:3696))
    round[i]=$2; pad[i]=$3; arm[i]=$4; copy[i]=$5
    wait4[i]=$9; gap[i]=$11; spawn[i]=$12; entry[i]=$13
    fetch[i]=$14; ro[i]=$15; bss[i]=$16; fixed[i]=$17
    stack[i]=$19; kernel[i]=$20; unknown[i]=$21
    require($9==$10+$11 && $17==$14+$15+$16 && $10==$17+$12+$13+$19+$21)
    if(i%2==1) {
        c=arm[i]=="t7s"?i:i-1
        b=c==i?i-1:i
        require(arm[c]=="t7s" && arm[b]==(pad[c]==3168?"t5s":"t4s") && copy[c]==copy[b])
        delta=wait4[c]-wait4[b]
        image=fixed[c]-fixed[b]
        launcher=spawn[c]-spawn[b]+entry[c]-entry[b]
        argument=gap[c]-gap[b]
        variable=stack[c]-stack[b]
        k=kernel[c]-kernel[b]
        other=unknown[c]-unknown[b]
        require(delta==image+launcher+argument+variable+other)
        print round[c],pad[c],arm[b],copy[c],arm[i-1],c,b,wait4[c],wait4[b],delta,
              fetch[c]-fetch[b],ro[c]-ro[b],bss[c]-bss[b],image,spawn[c]-spawn[b],entry[c]-entry[b],
              launcher,argument,stack[c],stack[b],variable-k,k,variable,other
        count_group(pad[c] "-all")
        count_group(pad[c] "-copy" copy[c])
        count_group(pad[c] (c<b?"-candidate-first":"-control-first"))
    }
}
END {
    require(NR==113)
    for(p=3168;p<=3696;p+=528) {
        report(p,"all")
        for(j=0;j<4;j++) report(p,"copy" j)
        report(p,"candidate-first")
        report(p,"control-first")
    }
}
