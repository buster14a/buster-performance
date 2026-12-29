#!/usr/bin/env bash
set -euo pipefail
LLVM23="/home/david/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin"
export PATH="$LLVM23:$PATH"
INPUTS="/home/david/buster-fast-bench/agy-6604-m1/wavefront-inputs"
cd ~/buster-fast-bench/agy-6604-m1

CC_FLAGS="$(awk '$1=="buster-cc" && $2=="compile" {for(i=3;i<=NF;i++) printf "%s ", $i}' src/buster/app/drivers.flags)"
CC_LINK="$(awk '$1=="buster-cc" && $2=="link" {for(i=3;i<=NF;i++) printf "%s ", $i}' src/buster/app/drivers.flags)"
Z5_FLAGS="-march=x86-64-v4 -maes -mgfni -mvaes -mavx512vbmi -mavx512vbmi2 -mavx512vpopcntdq -mavx512bitalg -mavx512vnni -mtune=znver5"
V3_FLAGS="-march=x86-64-v3 -maes -mpclmul"

echo "=== Pass 5 merged (a95870dd1) Building wf_bench + Zen 5 & v3 buster-cc in parallel ==="
rm -rf gates-tmp gates-tmp-v3
mkdir -p gates-tmp gates-tmp-v3
clang -O2 -Wall -Wextra -Werror -Isrc src/buster/tools/dev/bench.c -lm -o build/wf_bench &
P0=$!
clang $Z5_FLAGS $CC_FLAGS -Isrc -c src/buster/app/cc.c -o gates-tmp/wf_cc.o &
P1=$!
clang $Z5_FLAGS $CC_FLAGS -DBUSTER_WF_DBG=1 -Isrc -c src/buster/app/cc.c -o gates-tmp/wf_cc_dbg_raw.o &
P2=$!
clang $V3_FLAGS $CC_FLAGS -Isrc -c src/buster/app/cc.c -o gates-tmp-v3/wf_cc.o &
P3=$!
clang $V3_FLAGS $CC_FLAGS -DBUSTER_WF_DBG=1 -Isrc -c src/buster/app/cc.c -o gates-tmp-v3/wf_cc_dbg_raw.o &
P4=$!
wait $P0 $P1 $P2 $P3 $P4

./build/wf_bench --rename-dbg-obj gates-tmp/wf_cc_dbg_raw.o gates-tmp/wf_cc_dbg.o
./build/wf_bench --rename-dbg-obj gates-tmp-v3/wf_cc_dbg_raw.o gates-tmp-v3/wf_cc_dbg.o
clang gates-tmp/wf_cc.o gates-tmp/wf_cc_dbg.o -o gates-tmp/buster-cc $CC_LINK
clang gates-tmp-v3/wf_cc.o gates-tmp-v3/wf_cc_dbg.o -o gates-tmp-v3/buster-cc $CC_LINK

echo "=== Verifying Zen 5 vs v3 -g1 sqlite3.o byte-identity on benchpress ==="
SQL_DIR="$INPUTS/corpus/sqlite"
"$PWD/gates-tmp/buster-cc" -g1 -w -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION -I"$SQL_DIR" "$SQL_DIR/sqlite3.c" -o /tmp/m1_z5_p5.o
"$PWD/gates-tmp-v3/buster-cc" -g1 -w -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION -I"$SQL_DIR" "$SQL_DIR/sqlite3.c" -o /tmp/m1_v3_p5.o
sha256sum /tmp/m1_z5_p5.o /tmp/m1_v3_p5.o
cmp /tmp/m1_z5_p5.o /tmp/m1_v3_p5.o && echo "ZEN5_VS_V3_G1_BYTE_IDENTICAL=PASS"
rm -f /tmp/m1_z5_p5.o /tmp/m1_v3_p5.o

echo "=== Running Pass 5 merged paired sqlite3.c existing + new + perf stat ==="
bash pair-m1/run_opt_pair.sh
