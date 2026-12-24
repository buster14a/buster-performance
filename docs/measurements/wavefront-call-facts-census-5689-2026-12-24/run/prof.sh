#!/bin/bash
# prof.sh PROGRAM: cycles by function of the base arm, one line each: percent and name
export LC_ALL=C; D=$(cd "$(dirname "$0")" && pwd); n=$1; W=/dev/shm/5689p; rm -rf $W; mkdir -p $W $D/out; cp $D/prog/b.$n.0 $W/b; chmod +x $W/b
rec=(perf record -q -e cycles:u -F 20000 -o $W/data taskset -c 2)
case $n in
    link) cd $D/coff; "${rec[@]}" $W/b /BREPRO /NODEFAULTLIB /ENTRY:mainCRTStartup /SUBSYSTEM:CONSOLE /DEBUG:FULL /RAD_DEBUG /RAD_WORKERS:1 /OUT:$W/x.exe /PDB:$W/x.pdb @objs.rsp;;
    rad) "${rec[@]}" $W/b --rdi $D/in/radbin_c0g --out:$W/x.rdi --thread_count:1;;
    st) cd $W; "${rec[@]}" $W/b --size 25 --testset main;;
esac > /dev/null 2>&1
perf report -i $W/data --stdio --no-children -F overhead,symbol,dso -g none 2>/dev/null | grep -v '^#' | grep . > $D/out/prof.$n.txt; rm -rf $W
