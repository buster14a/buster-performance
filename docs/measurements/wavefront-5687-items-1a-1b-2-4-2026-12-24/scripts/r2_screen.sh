#!/usr/bin/env bash
set -euo pipefail
WORK="$HOME/buster-fast-bench/5687-ag"
OUT="$WORK/r2"
REPO="$WORK/buster"
CORPUS="/var/lib/buster-9700x/corpora/preprocessor-391e729af658"
VARIANTS=(base r2_r13_only p_only r_only p_only_r13 both_nou_r13 r2_mop_dc r2_mop_lw)

{
  echo "=== PRE HOST STATE ==="
  date -u
  cat /proc/loadavg
  ps -eo pid,psr,pcpu,comm --sort=-pcpu | head -n 10

  echo ""
  echo "=== BYTE-IDENTICAL OBJECT CHECK (p0) ==="
  rm -f /dev/shm/ag5687_r2_*.o
  for v in "${VARIANTS[@]}"; do
    "$OUT/bins/${v}_p0" -c -w -I"$CORPUS/sqlite" "$CORPUS/sqlite/sqlite3.c" -o "/dev/shm/ag5687_r2_${v}_sq.o"
    "$OUT/bins/${v}_p0" -c -w -I"$CORPUS/sqlite" "$CORPUS/sqlite/shell.c" -o "/dev/shm/ag5687_r2_${v}_sh.o"
    "$OUT/bins/${v}_p0" -c -w -D_XOPEN_SOURCE=700 -I"$CORPUS/libc/musl/arch/x86_64" -I"$CORPUS/libc/musl/arch/generic" -I"$CORPUS/musl-generated/obj/src/internal" -I"$CORPUS/libc/musl/src/include" -I"$CORPUS/libc/musl/src/internal" -I"$CORPUS/musl-generated/obj/include" -I"$CORPUS/libc/musl/include" "$CORPUS/libc/musl/src/stdio/vfprintf.c" -o "/dev/shm/ag5687_r2_${v}_vf.o"
    sha256sum "/dev/shm/ag5687_r2_${v}_sq.o" "/dev/shm/ag5687_r2_${v}_sh.o" "/dev/shm/ag5687_r2_${v}_vf.o"
    rm -f "/dev/shm/ag5687_r2_${v}_sq.o" "/dev/shm/ag5687_r2_${v}_sh.o" "/dev/shm/ag5687_r2_${v}_vf.o"
  done

  echo ""
  echo "=== SQLITE3 PERF STAT (-r 15, p0, CPU 2, non-multiplexed 2x4) ==="
  for v in "${VARIANTS[@]}"; do
    echo "--- $v (sqlite3) ---"
    taskset -c 2 perf stat -r 15 -e cycles:u,instructions:u,branch-misses:u,ls_stlf:u \
      "$OUT/bins/${v}_p0" -c -w -I"$CORPUS/sqlite" "$CORPUS/sqlite/sqlite3.c" -o /dev/shm/ag5687_r2_p.o 2>&1 | grep -E 'cycles:u|instructions:u|branch-misses:u|ls_stlf:u|seconds time'
    taskset -c 2 perf stat -r 15 -e l2_cache_req_stat.ls_rd_blk_c:u,op_cache_hit_miss.op_cache_miss:u,ic_tag_hit_miss.instruction_cache_miss:u,l2_cache_req_stat.dc_access_in_l2:u \
      "$OUT/bins/${v}_p0" -c -w -I"$CORPUS/sqlite" "$CORPUS/sqlite/sqlite3.c" -o /dev/shm/ag5687_r2_p.o 2>&1 | grep -E 'ls_rd_blk_c|op_cache_miss|instruction_cache_miss|dc_access_in_l2|seconds time'
  done

  echo ""
  echo "=== SHELL PERF STAT (-r 15, p0, CPU 2, non-multiplexed 2x4) ==="
  for v in "${VARIANTS[@]}"; do
    echo "--- $v (shell) ---"
    taskset -c 2 perf stat -r 15 -e cycles:u,instructions:u,branch-misses:u,ls_stlf:u \
      "$OUT/bins/${v}_p0" -c -w -I"$CORPUS/sqlite" "$CORPUS/sqlite/shell.c" -o /dev/shm/ag5687_r2_p.o 2>&1 | grep -E 'cycles:u|instructions:u|branch-misses:u|ls_stlf:u|seconds time'
    taskset -c 2 perf stat -r 15 -e l2_cache_req_stat.ls_rd_blk_c:u,op_cache_hit_miss.op_cache_miss:u,ic_tag_hit_miss.instruction_cache_miss:u,l2_cache_req_stat.dc_access_in_l2:u \
      "$OUT/bins/${v}_p0" -c -w -I"$CORPUS/sqlite" "$CORPUS/sqlite/shell.c" -o /dev/shm/ag5687_r2_p.o 2>&1 | grep -E 'ls_rd_blk_c|op_cache_miss|instruction_cache_miss|dc_access_in_l2|seconds time'
  done
  rm -f /dev/shm/ag5687_r2_p.o
} > "$OUT/r2_perf.txt" 2>&1

for PAD in 0 528 1056; do
  {
    echo "=== SQLITE3 --pair --copies 2 --reps 15 (p${PAD}) ==="
    "$REPO/build/wf_bench" --cpu 2 --copies 2 --copy-dir /dev/shm --reps 15 --bytes 9507037 --raw "$OUT/raw_sq_p${PAD}.raw" --pair -- \
      base "$OUT/bins/base_p${PAD}" -c -w -I"$CORPUS/sqlite" "$CORPUS/sqlite/sqlite3.c" -o /dev/shm/ag5687_r2_sq.o \
      ::: r2_r13_only "$OUT/bins/r2_r13_only_p${PAD}" -c -w -I"$CORPUS/sqlite" "$CORPUS/sqlite/sqlite3.c" -o /dev/shm/ag5687_r2_sq.o \
      ::: p_only "$OUT/bins/p_only_p${PAD}" -c -w -I"$CORPUS/sqlite" "$CORPUS/sqlite/sqlite3.c" -o /dev/shm/ag5687_r2_sq.o \
      ::: r_only "$OUT/bins/r_only_p${PAD}" -c -w -I"$CORPUS/sqlite" "$CORPUS/sqlite/sqlite3.c" -o /dev/shm/ag5687_r2_sq.o \
      ::: p_only_r13 "$OUT/bins/p_only_r13_p${PAD}" -c -w -I"$CORPUS/sqlite" "$CORPUS/sqlite/sqlite3.c" -o /dev/shm/ag5687_r2_sq.o \
      ::: both_nou_r13 "$OUT/bins/both_nou_r13_p${PAD}" -c -w -I"$CORPUS/sqlite" "$CORPUS/sqlite/sqlite3.c" -o /dev/shm/ag5687_r2_sq.o \
      ::: r2_mop_dc "$OUT/bins/r2_mop_dc_p${PAD}" -c -w -I"$CORPUS/sqlite" "$CORPUS/sqlite/sqlite3.c" -o /dev/shm/ag5687_r2_sq.o \
      ::: r2_mop_lw "$OUT/bins/r2_mop_lw_p${PAD}" -c -w -I"$CORPUS/sqlite" "$CORPUS/sqlite/sqlite3.c" -o /dev/shm/ag5687_r2_sq.o

    echo ""
    echo "=== SHELL --pair --copies 2 --reps 15 (p${PAD}) ==="
    "$REPO/build/wf_bench" --cpu 2 --copies 2 --copy-dir /dev/shm --reps 15 --bytes 1992510 --raw "$OUT/raw_sh_p${PAD}.raw" --pair -- \
      base "$OUT/bins/base_p${PAD}" -c -w -I"$CORPUS/sqlite" "$CORPUS/sqlite/shell.c" -o /dev/shm/ag5687_r2_sh.o \
      ::: r2_r13_only "$OUT/bins/r2_r13_only_p${PAD}" -c -w -I"$CORPUS/sqlite" "$CORPUS/sqlite/shell.c" -o /dev/shm/ag5687_r2_sh.o \
      ::: p_only "$OUT/bins/p_only_p${PAD}" -c -w -I"$CORPUS/sqlite" "$CORPUS/sqlite/shell.c" -o /dev/shm/ag5687_r2_sh.o \
      ::: r_only "$OUT/bins/r_only_p${PAD}" -c -w -I"$CORPUS/sqlite" "$CORPUS/sqlite/shell.c" -o /dev/shm/ag5687_r2_sh.o \
      ::: p_only_r13 "$OUT/bins/p_only_r13_p${PAD}" -c -w -I"$CORPUS/sqlite" "$CORPUS/sqlite/shell.c" -o /dev/shm/ag5687_r2_sh.o \
      ::: both_nou_r13 "$OUT/bins/both_nou_r13_p${PAD}" -c -w -I"$CORPUS/sqlite" "$CORPUS/sqlite/shell.c" -o /dev/shm/ag5687_r2_sh.o \
      ::: r2_mop_dc "$OUT/bins/r2_mop_dc_p${PAD}" -c -w -I"$CORPUS/sqlite" "$CORPUS/sqlite/shell.c" -o /dev/shm/ag5687_r2_sh.o \
      ::: r2_mop_lw "$OUT/bins/r2_mop_lw_p${PAD}" -c -w -I"$CORPUS/sqlite" "$CORPUS/sqlite/shell.c" -o /dev/shm/ag5687_r2_sh.o

    rm -f /dev/shm/ag5687_r2_sq.o /dev/shm/ag5687_r2_sh.o
  } > "$OUT/pair_p${PAD}.txt" 2>&1
done

{
  echo ""
  echo "=== POST HOST STATE ==="
  date -u
  cat /proc/loadavg
  ps -eo pid,psr,pcpu,comm --sort=-pcpu | head -n 10
} >> "$OUT/r2_perf.txt" 2>&1

touch "$OUT/R2_DONE"
