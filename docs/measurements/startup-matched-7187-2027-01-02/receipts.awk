# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Join schedule, immutable images, copy receipt, lock log and per-process counts.
function check(ok, why) {
    if (!ok) {
        print "receipt error", FILENAME, FNR, why >"/dev/stderr"
        exit 2
    }
}
function number(s) { check(s~/^[0-9]+$/, "integer"); return s+0 }
function next_line(file) {
    check((getline row < file)==1, file)
    return row
}
function done(file) {
    check((getline row < file)==0, "tail " file)
    close(file)
}
BEGIN {
    OFS="\t"
    print "index","cycle","round","pad","slot","arm","copy","name","original_minflt","path","inode","wait4","self_minflt","samples","object_bytes"
}
FILENAME~/images.sha256$/ {
    split($2,path,"/")
    hash[path[1],substr(path[2],2)]=$1
    next
}
FILENAME~/copies.tsv$/ {
    if (FNR==1) next
    check($1==3168 || $1==3696, "pad")
    arm=$1==3168 ? "t5s" : "t4s"
    check(($2==arm || $2=="t7s") && $3~/^[0-3]$/,"arm or copy")
    id=$2=="t7s"?5:($1==3168?3:1)
    check($4==sprintf("a%02dc%02d",id,$3), "file name")
    check(number($5)>0 && number($6)>0 && !seen[$5,$6]++, "inode reuse")
    check(!inode[$1,$4] && "x"$7=="x"hash[$2,$1], "copy digest")
    inode[$1,$4]=$6
    copies++
    next
}
FILENAME~/locks\/[0-6].log$/ {
    if($1=="launch") {
        check($2==launches++, "execution order")
        logrow[$2]=$3 OFS $4 OFS $5 OFS $6 OFS $7 OFS $8
    }
    next
}
FILENAME~/schedule.tsv$/ && FNR>1 {
    i=FNR-2
    check($1==i && $2==int(i/16) && $3==int(i/4) && $4==(i%4<2?3168:3696), "schedule")
    check(logrow[i]==$3 OFS $4 OFS $5 OFS $6 OFS $7 OFS $8, "slot")
    name=$8
    ino=inode[$4,name]
    check(ino>0, "copy")
    visits[$4,name]++
    first[$4,$6]+=i%2==0
    file=sprintf("raw/%03d",i)
    dir="dirs/" $4
    prefix=next_line(dir)
    done(dir)
    check(index(prefix,"/dev/shm/wf7187-units.")==1 && length(prefix)==30,"tmpfs path")
    bin=prefix "/" name
    out=file ".out"
    check(split(next_line(out),x)==4 && x[1]==1 && x[3]==0 && x[4]==1504,"child output")
    done(out)
    faults=number(x[2])
    err=file ".err"
    check(next_line(err)=="VERIFY_START bin=" bin " ino=" ino " prefix=00 argc=7 stack_ptrs=12 stack_bytes=332 expected_procs=1 list_sha256=" digest, "launcher identity")
    check(next_line(err)=="VERIFY_DONE spawned_processes=1 list_sha256=" digest, "completion")
    check(split(next_line(err),u)==10 && u[1]=="RUSAGE" && u[2]~/^self_minflt=[0-9]+$/, "rusage")
    self=number(substr(u[2],13))
    check(u[3]=="self_majflt=0" && u[4]=="child_minflt=" faults && u[5]=="child_majflt=0" &&
          u[6]=="total_minflt=" (self+faults) && u[7]=="total_majflt=0", "major or total")
    check(u[8]=="self_per_file=" self ".000" && u[9]=="child_per_file=" faults ".000" &&
          u[10]=="total_per_file=" (self+faults) ".000", "per-file total")
    done(err)
    stats=file ".stats"
    delete records
    while ((getline line < stats)>0) {
        check(line!~/LOST|THROTTLE/, "lost events")
        split(line,f)
        if(f[2]=="events:") {
            if(f[1]=="SAMPLE" && records["SAMPLE"]) check(f[3]==records["SAMPLE"],"samples")
            records[f[1]]=number(f[3])
        }
    }
    close(stats)
    check(records["FORK"]==1 && records["EXIT"]==2 && records["SAMPLE"]>0 && records["TOTAL"]>records["SAMPLE"],"perf statistics")
    print $0,bin,ino,faults,self,records["SAMPLE"],x[4]
    groups++
}
END {
    check(groups==112 && launches==112 && copies==16, "incomplete record")
    for(k in inode) check(visits[k]==7, "rotation")
    for(k in first) check(first[k]==14, "pair order")
}
