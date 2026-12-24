#!/usr/bin/env bash
set -euo pipefail
WORK="$HOME/buster-fast-bench/5687-ag"
OUT="$WORK/screen"
REPO="$WORK/buster"
CORPUS="/var/lib/buster-9700x/corpora/preprocessor-391e729af658"

for PAD in "$@"; do
  RPT="$OUT/pair_p${PAD}.txt"
  {
    echo "=== PRE HOST STATE (p${PAD}) ==="
    date -u
    cat /proc/loadavg
    ps -eo pid,psr,pcpu,comm --sort=-pcpu | head -n 10

    echo ""
    echo "=== SQLITE3 --pair --copies 2 --reps 15 (p${PAD}) ==="
    "$REPO/build/wf_bench" --cpu 2 --copies 2 --copy-dir /dev/shm --reps 15 --bytes 9507037 --raw "$OUT/raw_sq_p${PAD}.raw" --pair -- \
      base "$OUT/bins/base_p${PAD}" -c -w -I"$CORPUS/sqlite" "$CORPUS/sqlite/sqlite3.c" -o /dev/shm/ag5687_sq.o \
      ::: s1 "$OUT/bins/s1_p${PAD}" -c -w -I"$CORPUS/sqlite" "$CORPUS/sqlite/sqlite3.c" -o /dev/shm/ag5687_sq.o \
      ::: s3c "$OUT/bins/s3c_p${PAD}" -c -w -I"$CORPUS/sqlite" "$CORPUS/sqlite/sqlite3.c" -o /dev/shm/ag5687_sq.o \
      ::: s3d "$OUT/bins/s3d_p${PAD}" -c -w -I"$CORPUS/sqlite" "$CORPUS/sqlite/sqlite3.c" -o /dev/shm/ag5687_sq.o \
      ::: mop_a "$OUT/bins/mop_a_p${PAD}" -c -w -I"$CORPUS/sqlite" "$CORPUS/sqlite/sqlite3.c" -o /dev/shm/ag5687_sq.o \
      ::: line_l2 "$OUT/bins/line_l2_p${PAD}" -c -w -I"$CORPUS/sqlite" "$CORPUS/sqlite/sqlite3.c" -o /dev/shm/ag5687_sq.o \
      ::: s3c_mopa "$OUT/bins/s3c_mopa_p${PAD}" -c -w -I"$CORPUS/sqlite" "$CORPUS/sqlite/sqlite3.c" -o /dev/shm/ag5687_sq.o \
      ::: s3d_mopa "$OUT/bins/s3d_mopa_p${PAD}" -c -w -I"$CORPUS/sqlite" "$CORPUS/sqlite/sqlite3.c" -o /dev/shm/ag5687_sq.o

    echo ""
    echo "=== SHELL --pair --copies 2 --reps 15 (p${PAD}) ==="
    "$REPO/build/wf_bench" --cpu 2 --copies 2 --copy-dir /dev/shm --reps 15 --bytes 1992510 --raw "$OUT/raw_sh_p${PAD}.raw" --pair -- \
      base "$OUT/bins/base_p${PAD}" -c -w -I"$CORPUS/sqlite" "$CORPUS/sqlite/shell.c" -o /dev/shm/ag5687_sh.o \
      ::: s1 "$OUT/bins/s1_p${PAD}" -c -w -I"$CORPUS/sqlite" "$CORPUS/sqlite/shell.c" -o /dev/shm/ag5687_sh.o \
      ::: s3c "$OUT/bins/s3c_p${PAD}" -c -w -I"$CORPUS/sqlite" "$CORPUS/sqlite/shell.c" -o /dev/shm/ag5687_sh.o \
      ::: s3d "$OUT/bins/s3d_p${PAD}" -c -w -I"$CORPUS/sqlite" "$CORPUS/sqlite/shell.c" -o /dev/shm/ag5687_sh.o \
      ::: mop_a "$OUT/bins/mop_a_p${PAD}" -c -w -I"$CORPUS/sqlite" "$CORPUS/sqlite/shell.c" -o /dev/shm/ag5687_sh.o \
      ::: line_l2 "$OUT/bins/line_l2_p${PAD}" -c -w -I"$CORPUS/sqlite" "$CORPUS/sqlite/shell.c" -o /dev/shm/ag5687_sh.o \
      ::: s3c_mopa "$OUT/bins/s3c_mopa_p${PAD}" -c -w -I"$CORPUS/sqlite" "$CORPUS/sqlite/shell.c" -o /dev/shm/ag5687_sh.o \
      ::: s3d_mopa "$OUT/bins/s3d_mopa_p${PAD}" -c -w -I"$CORPUS/sqlite" "$CORPUS/sqlite/shell.c" -o /dev/shm/ag5687_sh.o

    rm -f /dev/shm/ag5687_sq.o /dev/shm/ag5687_sh.o
    echo ""
    echo "=== POST HOST STATE (p${PAD}) ==="
    date -u
    cat /proc/loadavg
    ps -eo pid,psr,pcpu,comm --sort=-pcpu | head -n 10
  } > "$RPT" 2>&1
  touch "$OUT/PAIR_p${PAD}_DONE"
done
