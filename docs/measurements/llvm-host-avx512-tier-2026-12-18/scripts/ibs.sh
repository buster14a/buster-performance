#!/bin/bash
# ibs.sh OUTDIR: precise samples of arm v4 on both workloads (one hold).
set -u
OUT=$1
KT=${KT:-$HOME/llvm-host-isa-kt}
CPU=${CPU:-2}
bin=$KT/arms/v4/bin
EV=cycles:upp
perf record -q -e $EV -c 20011 -o /dev/null -- true 2>/dev/null || EV=ibs_op//
echo "event $EV" > $OUT/ibs-event.txt
taskset -c $CPU perf record -q -e $EV -c 20011 -o $OUT/ibs-sqlite.data -- \
    $bin/clang-23 --target=x86_64-linux-gnu -march=x86-64 -O2 -c $KT/inputs/sqlite3.c -o /dev/shm/kt-ibs.o
(cd $KT/inputs/lld-repro && taskset -c $CPU perf record -q -e $EV -c 20011 -o $OUT/ibs-lld.data -- \
    $bin/ld.lld @response.txt -o /dev/shm/kt-ibs.out --threads=1 --build-id=none)
for w in sqlite lld; do
    perf script --no-demangle -i $OUT/ibs-$w.data -F comm,dso,sym,symoff > $OUT/ibs-$w.txt 2>/dev/null
done
rm -f /dev/shm/kt-ibs.o /dev/shm/kt-ibs.out $OUT/ibs-*.data
