#!/usr/bin/env bash
set -euo pipefail
WORK="$HOME/buster-fast-bench/5687-ag"
OUT="$WORK/screen"
CORPUS="/var/lib/buster-9700x/corpora/preprocessor-391e729af658"
RPT="$OUT/perf_screen.txt"

{
  echo "=== PRE HOST STATE ==="
  date -u
  cat /proc/loadavg
  ps -eo pid,psr,pcpu,comm --sort=-pcpu | head -n 10

  VARIANTS=(base s1 s3c s3d mop_a line_l2 s3c_mopa s3d_mopa)
  echo ""
  echo "=== BYTE-IDENTICAL OBJECT CHECK (p0) ==="
  rm -f /dev/shm/ag5687_sha_*.o
  for v in "${VARIANTS[@]}"; do
    "$OUT/bins/${v}_p0" -c -w -I"$CORPUS/sqlite" "$CORPUS/sqlite/sqlite3.c" -o "/dev/shm/ag5687_sha_${v}_sq.o"
    "$OUT/bins/${v}_p0" -c -w -I"$CORPUS/sqlite" "$CORPUS/sqlite/shell.c" -o "/dev/shm/ag5687_sha_${v}_sh.o"
    "$OUT/bins/${v}_p0" -c -w -D_XOPEN_SOURCE=700 -I"$CORPUS/libc/musl/arch/x86_64" -I"$CORPUS/libc/musl/arch/generic" -I"$CORPUS/musl-generated/obj/src/internal" -I"$CORPUS/libc/musl/src/include" -I"$CORPUS/libc/musl/src/internal" -I"$CORPUS/musl-generated/obj/include" -I"$CORPUS/libc/musl/include" "$CORPUS/libc/musl/src/stdio/vfprintf.c" -o "/dev/shm/ag5687_sha_${v}_vf.o"
    sha256sum "/dev/shm/ag5687_sha_${v}_sq.o" "/dev/shm/ag5687_sha_${v}_sh.o" "/dev/shm/ag5687_sha_${v}_vf.o"
    rm -f "/dev/shm/ag5687_sha_${v}_sq.o" "/dev/shm/ag5687_sha_${v}_sh.o" "/dev/shm/ag5687_sha_${v}_vf.o"
  done

  echo ""
  echo "=== SQLITE3 PERF STAT (-r 15, p0, CPU 2, non-multiplexed 2x4) ==="
  for v in "${VARIANTS[@]}"; do
    echo "--- $v (sqlite3) ---"
    taskset -c 2 perf stat -r 15 -e cycles:u,instructions:u,branch-misses:u,ls_stlf:u \
      "$OUT/bins/${v}_p0" -c -w -I"$CORPUS/sqlite" "$CORPUS/sqlite/sqlite3.c" -o /dev/shm/ag5687_p.o 2>&1 | grep -E 'cycles:u|instructions:u|branch-misses:u|ls_stlf:u|seconds time'
    taskset -c 2 perf stat -r 15 -e l2_cache_req_stat.ls_rd_blk_c:u,op_cache_hit_miss.op_cache_miss:u,ic_tag_hit_miss.instruction_cache_miss:u,l2_cache_req_stat.dc_access_in_l2:u \
      "$OUT/bins/${v}_p0" -c -w -I"$CORPUS/sqlite" "$CORPUS/sqlite/sqlite3.c" -o /dev/shm/ag5687_p.o 2>&1 | grep -E 'ls_rd_blk_c|op_cache_miss|instruction_cache_miss|dc_access_in_l2|seconds time'
  done

  echo ""
  echo "=== SHELL PERF STAT (-r 15, p0, CPU 2, non-multiplexed 2x4) ==="
  for v in "${VARIANTS[@]}"; do
    echo "--- $v (shell) ---"
    taskset -c 2 perf stat -r 15 -e cycles:u,instructions:u,branch-misses:u,ls_stlf:u \
      "$OUT/bins/${v}_p0" -c -w -I"$CORPUS/sqlite" "$CORPUS/sqlite/shell.c" -o /dev/shm/ag5687_p.o 2>&1 | grep -E 'cycles:u|instructions:u|branch-misses:u|ls_stlf:u|seconds time'
    taskset -c 2 perf stat -r 15 -e l2_cache_req_stat.ls_rd_blk_c:u,op_cache_hit_miss.op_cache_miss:u,ic_tag_hit_miss.instruction_cache_miss:u,l2_cache_req_stat.dc_access_in_l2:u \
      "$OUT/bins/${v}_p0" -c -w -I"$CORPUS/sqlite" "$CORPUS/sqlite/shell.c" -o /dev/shm/ag5687_p.o 2>&1 | grep -E 'ls_rd_blk_c|op_cache_miss|instruction_cache_miss|dc_access_in_l2|seconds time'
  done

  RAD_BUILD="$HOME/buster-fast-bench/wf-vs-tape-agy/rad/raddebugger-tape-5b0d5f6/raddebugger/build"
  if [ -d "$RAD_BUILD" ]; then
    echo ""
    echo "=== RADDBG_MAIN.C PERF STAT (-r 5, p0, CPU 2, base vs line_l2) ==="
    RAD_ARGS=(-c -w -mcx16 -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 '-DBUILD_GIT_HASH="5b0d5f6"' -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103 -nostdinc -I../src -I../local -I../../headers/gui/freetype2 -I../../headers/gui/libpng16 -isystem ../../headers/gui -isystem ../../headers/clang -isystem ../../headers/system ../src/raddbg/raddbg_main.c)
    (
      cd "$RAD_BUILD"
      for v in base line_l2 s3c s3d mop_a; do
        echo "--- $v (raddbg) ---"
        taskset -c 2 perf stat -r 5 -e cycles:u,instructions:u,branch-misses:u,ls_stlf:u \
          "$OUT/bins/${v}_p0" "${RAD_ARGS[@]}" -o "/dev/shm/ag5687_rad_${v}.o" 2>&1 | grep -E 'cycles:u|instructions:u|branch-misses:u|ls_stlf:u|seconds time'
        taskset -c 2 perf stat -r 5 -e l2_cache_req_stat.ls_rd_blk_c:u,op_cache_hit_miss.op_cache_miss:u,ic_tag_hit_miss.instruction_cache_miss:u,l2_cache_req_stat.dc_access_in_l2:u \
          "$OUT/bins/${v}_p0" "${RAD_ARGS[@]}" -o "/dev/shm/ag5687_rad_${v}.o" 2>&1 | grep -E 'ls_rd_blk_c|op_cache_miss|instruction_cache_miss|dc_access_in_l2|seconds time'
      done
      echo "--- raddbg SHA-256 ---"
      sha256sum /dev/shm/ag5687_rad_*.o
      rm -f /dev/shm/ag5687_rad_*.o
    )
  fi

  rm -f /dev/shm/ag5687_p.o
  echo ""
  echo "=== EXACT eng->mop_count BASELINE ANALYSIS ==="
  python3 "$WORK/analyze_mop_count.py"
  cat "$WORK/baseline_unthrottled/mop_count_analysis.txt"
  echo ""
  echo "=== POST HOST STATE ==="
  date -u
  cat /proc/loadavg
  ps -eo pid,psr,pcpu,comm --sort=-pcpu | head -n 10
} > "$RPT" 2>&1
touch "$OUT/PERF_DONE"
