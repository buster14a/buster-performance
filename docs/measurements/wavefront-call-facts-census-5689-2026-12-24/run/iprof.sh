#!/bin/bash
# iprof.sh PROGRAM: instructions by function of the base arm (b) and of the one with constants (s): a sample every 100,003rd (rad: 20,011th)
export LC_ALL=C; D=$(cd "$(dirname "$0")" && pwd); n=$1; W=/dev/shm/5689p; rm -rf $W; mkdir -p $W $D/out2
for a in b s; do cp $D/prog/$a.$n.0 $W/$a; chmod +x $W/$a
    rec=(perf record -q -e instructions:u -c 100003 -o $W/data taskset -c 2)
    case $n in
        link) (cd $D/coff; "${rec[@]}" $W/$a /BREPRO /NODEFAULTLIB /ENTRY:mainCRTStartup /SUBSYSTEM:CONSOLE /DEBUG:FULL /RAD_DEBUG /RAD_WORKERS:1 /OUT:$W/x.exe /PDB:$W/x.pdb @objs.rsp);;
        rad) rec[6]=20011; "${rec[@]}" $W/$a --rdi $D/in/radbin_c0g --out:$W/x.rdi --thread_count:1;;
    esac > /dev/null 2>&1
    perf report -i $W/data --stdio --no-children -F sample,symbol -g none 2>/dev/null | grep -v '^#' | grep . > $D/out2/iprof.$n.$a.txt
done; rm -rf $W
