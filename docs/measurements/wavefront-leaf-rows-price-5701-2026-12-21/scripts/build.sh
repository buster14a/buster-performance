#!/usr/bin/env bash
# Builds the stock and the switched B1 harness and the B2 harness, then writes the dumps of leaf modes 0, 1 and 3.
set -euo pipefail
. "$(dirname "$0")/common.sh"
cd "$W"
mkdir -p bin dumps logs
FLAGS=(-std=c17 -O3 -march=znver5 -fno-strict-aliasing -DNDEBUG -g -Wall -Wextra -Wno-unused-function -Werror)
"$CLANG" --version | head -n 1 > logs/clang_version.txt
"$CLANG" "${FLAGS[@]}" -Istock/src -Istock/tools/wavefront stock/tools/wavefront/wf_opt_b1_test.c -o bin/b1_stock -lm
"$CLANG" "${FLAGS[@]}" -Itree/src -Itree/tools/wavefront tree/tools/wavefront/wf_opt_b1_test.c -o bin/b1 -lm
"$CLANG" "${FLAGS[@]}" -Itree/src -Itree/tools/wavefront tree/tools/wavefront/wf_opt_b2_test.c -o bin/b2 -lm
"$CLANG" -std=c17 -O2 -march=znver5 -fno-strict-aliasing -Wno-unused-function -Itree/src -Itree/src/buster/compiler -Itree/tools/wavefront tree/tools/g1/ophist.c -o bin/ophist -lm
: > logs/dumps.log
bin/b1_stock --file "$SQL_C" --dump-bin dumps/stock.wfir "${SQL_FLAGS[@]}" >> logs/dumps.log 2>&1
for m in 0 1 3; do
    WF_B1_LEAF_STATS=1 WF_B1_LEAF_MODE=$m bin/b1 --file "$SQL_C" --dump-bin dumps/m$m.wfir "${SQL_FLAGS[@]}" >> logs/dumps.log 2>&1
done
WF_B1_LEAF_STATS=1 WF_B1_LEAF_MODE=2 bin/b1 --file "$SQL_C" --no-verify --dump-bin dumps/m2.wfir "${SQL_FLAGS[@]}" >> logs/dumps.log 2>&1
for d in stock m0 m1 m2 m3; do
    echo "== $d" >> logs/ophist.txt
    bin/ophist dumps/$d.wfir >> logs/ophist.txt
done
sha256sum dumps/*.wfir bin/b1_stock bin/b1 bin/b2 > logs/sha256.txt
for d in m0 m1 m3; do
    for k in live match all; do
        echo "== $d $k: $(bin/b2 --dump dumps/$d.wfir --kernel $k --iters 1 2>&1 | tail -n 1)" >> logs/b2_smoke.txt
    done
done
grep -a "g1\]\|fns=\|FAIL" logs/dumps.log
cat logs/ophist.txt logs/sha256.txt logs/b2_smoke.txt
