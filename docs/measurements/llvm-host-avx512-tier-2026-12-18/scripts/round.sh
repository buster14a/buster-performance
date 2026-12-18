#!/bin/bash
# round.sh ROUND OUTDIR [ARM...]: one interleaved round of every arm on both workloads.
# Arms are arguments, not environment, so they survive exclusive.sh whatever it passes on.
# Run only through ~/buster-fast-bench/exclusive.sh (one hold per round).
set -u
ROUND=$1
OUT=$2
KT=${KT:-$HOME/llvm-host-isa-kt}
CPU=${CPU:-2}
ARMS=("${@:3}")                # the first arm is the reference every output is compared with
[ ${#ARMS[@]} -eq 0 ] && ARMS=(v3 v4 v4s)
REF=${ARMS[0]}
EVENTS=task-clock,cycles:u,cycles:k,instructions:u,instructions:k
n=${#ARMS[@]}
status=0
for ((i = 0; i < n; i++)); do
    arm=${ARMS[$(( (i + ROUND) % n ))]}
    bin=$KT/arms/$arm/bin
    taskset -c $CPU perf stat -x, -o $OUT/r$ROUND-$arm-sqlite.perf -e $EVENTS -- \
        $KT/rusage_run $OUT/r$ROUND-$arm-sqlite.rus -- \
        $bin/clang-23 --target=x86_64-linux-gnu -march=x86-64 -O2 -c $KT/inputs/sqlite3.c -o /dev/shm/kt-$arm-sqlite3.o
    rc=$?
    if [ $rc -ne 0 ]; then echo "r$ROUND $arm sqlite exit $rc" >> $OUT/errors.txt; status=1; fi
    (cd $KT/inputs/lld-repro && taskset -c $CPU perf stat -x, -o $OUT/r$ROUND-$arm-lld.perf -e $EVENTS -- \
        $KT/rusage_run $OUT/r$ROUND-$arm-lld.rus -- \
        $bin/ld.lld @response.txt -o /dev/shm/kt-$arm-clang.out --threads=1 --build-id=none)
    rc=$?
    if [ $rc -ne 0 ]; then echo "r$ROUND $arm lld exit $rc" >> $OUT/errors.txt; status=1; fi
done
# Host ISA must not change the outputs.
for arm in "${ARMS[@]}"; do
    for w in sqlite3.o clang.out; do
        if ! cmp -s /dev/shm/kt-$REF-$w /dev/shm/kt-$arm-$w; then
            echo "r$ROUND $arm $w differs from $REF" >> $OUT/errors.txt; status=1
        fi
    done
done
sha256sum /dev/shm/kt-$REF-sqlite3.o /dev/shm/kt-$REF-clang.out > $OUT/r$ROUND-outputs.sha256
rm -f /dev/shm/kt-*-sqlite3.o /dev/shm/kt-*-clang.out
exit $status
