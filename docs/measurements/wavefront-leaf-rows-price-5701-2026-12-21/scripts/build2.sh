#!/usr/bin/env bash
# Builds the second B1 harness (tree2: modes 0 and 2 inline in the stock function's shape, modes 1 and 3 out of line)
# and checks that its dumps are the first harness's.
set -euo pipefail
. "$(dirname "$0")/common.sh"
cd "$W"
mkdir -p dumps2
FLAGS=(-std=c17 -O3 -march=znver5 -fno-strict-aliasing -DNDEBUG -g -Wall -Wextra -Wno-unused-function -Werror)
"$CLANG" "${FLAGS[@]}" -Itree2/src -Itree2/tools/wavefront tree2/tools/wavefront/wf_opt_b1_test.c -o bin/b1v2 -lm
: > logs/dumps2.log
for m in 0 1 3; do
    WF_B1_LEAF_STATS=1 WF_B1_LEAF_MODE=$m bin/b1v2 --file "$SQL_C" --dump-bin dumps2/m$m.wfir "${SQL_FLAGS[@]}" >> logs/dumps2.log 2>&1
done
WF_B1_LEAF_STATS=1 WF_B1_LEAF_MODE=2 bin/b1v2 --file "$SQL_C" --no-verify --dump-bin dumps2/m2.wfir "${SQL_FLAGS[@]}" >> logs/dumps2.log 2>&1
for m in 0 1 2 3; do
    cmp dumps/m$m.wfir dumps2/m$m.wfir && echo "m$m: dump identical to the first harness's" >> logs/dumps2.log
done
sha256sum bin/b1v2 >> logs/sha256.txt
grep -a "g1\]\|fns=\|FAIL\|identical" logs/dumps2.log
rm -rf dumps2
