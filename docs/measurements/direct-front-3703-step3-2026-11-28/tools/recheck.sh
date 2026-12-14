#!/bin/bash
# recheck.sh: after the scan's parity changed (a deposit and a subtraction for the carry-less multiply): the corpus's
# objects by the vector target's build, pass A against its second reading, and both fronts on random texts.
S=/scratch
CC=$(ls -d /root/.cache/buster/toolchain/*/llvm-*/bin | head -1)/clang
$S/t/verify-objects.sh 2>&1 | tail -9
echo "== pass A against its second reading"
cd $S/dev && $CC -march=native -O2 -g -fwrapv -funsigned-char -fno-strict-aliasing -Wno-unused-function -Wno-unused-variable -Wno-unused-const-variable -I/home/user/buster/src scan_check.c -o scan_check_fast 2>&1 | tail -3
(./scan_check_fast --random 2000000 9201 2>&1 | tail -1) & (./scan_check_fast --random 2000000 9202 2>&1 | tail -1) & (xargs -a files.txt ./scan_check_fast 2>&1 | tail -1) & wait
echo "== token streams"; sh $S/dev/mk-tokdump.sh 2>&1 | tail -2; $S/t/tall.sh 2>&1 | cut -c1-200
echo "== both fronts on random texts"
cd $S/fuzz && sh mk.sh 2>&1 | tail -3 && rm -rf last3 && mkdir -p last3
for seed in 101 102 103; do mkdir -p last3/s$seed; (cd last3/s$seed && ../../frontfuzz --seed $seed --cases 20000 --dir ../../inc --keep-going --verbose > ../run-$seed.log 2>&1) & done; wait
grep -h "^seed" last3/run-*.log | sort -u
grep -h "streams differ\|head with step\|head hangs" last3/run-*.log | cut -c1-160
echo "== done"
