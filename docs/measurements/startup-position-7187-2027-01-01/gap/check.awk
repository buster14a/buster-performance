# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Convert one child receipt and the corresponding period-one event stream.
function require(ok) { if (!ok) {print FILENAME,FNR,"bad gap record" >"/dev/stderr"; fail=1; exit 2} }
function emit() {
    require(lines > 70 && pre == 2 && fixed == 77 && post == fixed + variable)
    printf "%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\n", r,pad,bytes,wait4,pre,fixed,variable,pre+post,wait4-pre-post,int((bytes+8+4095)/4096)
    count++
}
BEGIN {
    print "round\tpadding\tbytes\twait4\tpre\tfixed\tvariable\tperf\tgap\tpredicted"
    split("40 3796 3797 4136 7892 7893 8232", pads)
    for (i in pads) allowed[pads[i]]=1
}
FNR==1 {
    if (NR!=1) emit()
    split(FILENAME,parts,"/"); split(parts[3],attr,/[.-]/)
    r=attr[1];pad=attr[2];bytes=292+pad
    require(r~/^[0-3]$/ && pad in allowed && !seen[r,pad]++)
    require(NF==4 && $1==1 && $2>0 && $3==0 && $4==1504)
    wait4=$2;pre=fixed=variable=post=0
}
FNR==2 {
    require($1=="VERIFY_START" && $2~/^bin=\/dev\/shm\/wf7187-units\.[a-zA-Z0-9]+\/a00c00$/ && $3~/^ino=[1-9][0-9]*$/)
    if (NR==2) {path=$2; inode=$3}
    require($2==path && $3==inode && $4=="prefix=00" && $5=="argc=7" && $6=="stack_ptrs=12")
    require($7=="stack_bytes="bytes && $8=="expected_procs=1" && $9=="list_sha256="hash)
}
FNR==3 {require($0=="VERIFY_DONE spawned_processes=1 list_sha256="hash)}
FNR==4 {require($1=="RUSAGE" && $3=="self_majflt=0" && $4=="child_minflt="wait4 && $5=="child_majflt=0")}
FNR==5 {require($0=="lost 0")}
FNR==6 {require($1=="pid" && $2>0 && !pids[$2]++)}
FNR>=7 {
    require(NF==3)
    if ($1=="launcher") {require(!post && $2=="high" && $3=="high");pre++}
    else {
        require($1=="image" && ($2=="high" || $2~/^[0-9a-f]+$/) && ($3=="high" || $3~/^[0-9a-f]+$/))
        post++
        if ($2=="high") variable++
        else fixed++
    }
}
{lines=FNR}
END {if(fail)exit 2;emit();require(count==28)}
