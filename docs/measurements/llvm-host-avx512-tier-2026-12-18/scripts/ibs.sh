#!/bin/bash
# ibs.sh OUTDIR [ARM]: precise samples of ARM (default v4) on both workloads (one hold).
set -u
OUT=$1
KT=${KT:-$HOME/llvm-host-isa-kt}
CPU=${CPU:-2}
bin=$KT/arms/${2:-v4}/bin
EV=cycles:upp                       # on AMD, precise cycles are taken with IBS
probe=/dev/shm/kt-ibs-probe.data    # perf record cannot write its file to /dev/null
perf record -q -e $EV -c 20011 -o $probe -- true 2>/dev/null || EV=ibs_op//
rm -f $probe
echo "event $EV" > $OUT/ibs-event.txt
taskset -c $CPU perf record -q -e $EV -c 20011 -o /dev/shm/kt-ibs-sqlite.data -- \
    $bin/clang-23 --target=x86_64-linux-gnu -march=x86-64 -O2 -c $KT/inputs/sqlite3.c -o /dev/shm/kt-ibs.o
(cd $KT/inputs/lld-repro && taskset -c $CPU perf record -q -e $EV -c 20011 -o /dev/shm/kt-ibs-lld.data -- \
    $bin/ld.lld @response.txt -o /dev/shm/kt-ibs.out --threads=1 --build-id=none)
for w in sqlite lld; do
    perf script --no-demangle -i /dev/shm/kt-ibs-$w.data -F ip,sym,symoff,dso > $OUT/ibs-$w.txt 2> $OUT/ibs-$w.err
done
rm -f /dev/shm/kt-ibs.o /dev/shm/kt-ibs.out /dev/shm/kt-ibs-*.data
