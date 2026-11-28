#!/bin/bash
# final-checks.sh: the last tree's checks beside its objects: the call graph, the token streams at five steps, pass A
# against its second reading, and both fronts on random texts (three seeds at once, then a sanitized run).
S=/scratch
CC=$(ls -d /root/.cache/buster/*/bin/clang 2>/dev/null | head -1); [ -n "$CC" ] || CC=$(ls -d /root/.cache/buster/toolchain/*/llvm-*/bin | head -1)/clang
cd /home/user/buster
echo "== call graph"; ./build.sh check-call-graph --config Release 2>&1 | tail -2
echo "== token streams"; sh $S/dev/mk-tokdump.sh 2>&1 | tail -3; $S/t/tall.sh 2>&1 | cut -c1-300
echo "== pass A against its second reading"
cd $S/dev && $CC -march=native -O2 -g -fwrapv -funsigned-char -fno-strict-aliasing -Wno-unused-function -Wno-unused-variable -Wno-unused-const-variable -I/home/user/buster/src scan_check.c -o scan_check_fast 2>&1 | tail -3
(./scan_check_fast --random 2000000 9101 2>&1 | tail -1) & (./scan_check_fast --random 2000000 9102 2>&1 | tail -1) & (xargs -a files.txt ./scan_check_fast 2>&1 | tail -1) & wait
echo "== both fronts on random texts"
cd $S/fuzz && sh mk.sh 2>&1 | tail -3 && sh mk.sh san 2>&1 | tail -3
mkdir -p last && cd last
for seed in 91 92 93; do mkdir -p s$seed; (../frontfuzz --seed $seed --cases 40000 --dir s$seed --keep-going > run-$seed.log 2>&1) & done; wait
mkdir -p san; ../frontfuzz-san --seed 94 --cases 6000 --dir san --keep-going > run-san.log 2>&1
grep -h "^seed" run-*.log | sort -u
grep -h "^case" run-*.log | sed 's/^case [0-9]*: //' | cut -c1-70 | sort | uniq -c | sort -rn | head -20
echo "== done"
