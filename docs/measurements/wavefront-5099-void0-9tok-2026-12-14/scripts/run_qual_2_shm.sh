#!/usr/bin/env bash
set -euo pipefail
ROOT="$HOME/buster-fast-bench/5099-opencode"
WB="$ROOT/bin/wf_bench"
CORPUS="/var/lib/buster-9700x/corpora/preprocessor-391e729af658"
RAD="$HOME/buster-fast-bench/4961-neon/corpora/rad/raddebugger/build"
RAD_FLAGS=(-c -w -O0 -g -mcx16 -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 "-DBUILD_GIT_HASH=\"5b0d5f6\"" -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103 -nostdinc -I../src -I../local -I../../headers/gui/freetype2 -I../../headers/gui/libpng16 -isystem ../../headers/gui -isystem ../../headers/clang -isystem ../../headers/system)
rm -rf /dev/shm/wf5099
mkdir -p /dev/shm/wf5099 "$ROOT/results/raw_shm"
for p in 0 1040 2096; do
  cp --reflink=never "$ROOT/bin/base/buster-wf-cc-p$p" "/dev/shm/wf5099/base_p$p"
  cp --reflink=never "$ROOT/bin/head/buster-wf-cc-p$p" "/dev/shm/wf5099/head_p$p"
done

echo "=== Host snapshot (start) ==="
cat /proc/loadavg
ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 6

echo "=== sqlite3 (21 reps x 3 placements) ==="
for p in 0 1040 2096; do
  "$WB" --reps 21 --bytes 9507037 --raw "$ROOT/results/raw_shm/sqlite3_p$p.raw" --pair -- base "/dev/shm/wf5099/base_p$p" -c -w -I"$CORPUS/sqlite" "$CORPUS/sqlite/sqlite3.c" -o /dev/shm/wf5099/b.o ::: head "/dev/shm/wf5099/head_p$p" -c -w -I"$CORPUS/sqlite" "$CORPUS/sqlite/sqlite3.c" -o /dev/shm/wf5099/h.o | tail -n 3
done

echo "=== shell (15 reps x 3 placements) ==="
for p in 0 1040 2096; do
  "$WB" --reps 15 --bytes 1182638 --raw "$ROOT/results/raw_shm/shell_p$p.raw" --pair -- base "/dev/shm/wf5099/base_p$p" -c -w -I"$CORPUS/sqlite" "$CORPUS/sqlite/shell.c" -o /dev/shm/wf5099/b.o ::: head "/dev/shm/wf5099/head_p$p" -c -w -I"$CORPUS/sqlite" "$CORPUS/sqlite/shell.c" -o /dev/shm/wf5099/h.o | tail -n 3
done

echo "=== raddbg (5 reps x 3 placements) ==="
(cd "$RAD" && for p in 0 1040 2096; do
  "$WB" --reps 5 --bytes 35518000 --raw "$ROOT/results/raw_shm/raddbg_p$p.raw" --pair -- base "/dev/shm/wf5099/base_p$p" "${RAD_FLAGS[@]}" ../src/raddbg/raddbg_main.c -o /dev/shm/wf5099/b.o ::: head "/dev/shm/wf5099/head_p$p" "${RAD_FLAGS[@]}" ../src/raddbg/raddbg_main.c -o /dev/shm/wf5099/h.o | tail -n 3
done)

echo "=== Host snapshot (end) ==="
cat /proc/loadavg
ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 6
rm -rf /dev/shm/wf5099
