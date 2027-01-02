#!/usr/bin/env bash
set -euo pipefail

DIR="$HOME/buster-fast-bench/7276-neon"
SHM="/dev/shm/wf7276-$$"
CLANG="/home/david/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang"
FLAGS="-O3 -Wall -Wextra -Werror -march=x86-64-v4 -maes -mgfni -mvaes -mavx512vbmi -mavx512vbmi2 -mavx512vpopcntdq -mavx512bitalg -mavx512vnni -mtune=znver5"

cleanup() {
    rm -rf "$SHM" "$DIR/sqlite3_work.c" "$DIR/raddbg_views_work.c" "$DIR/dbg_engine_ctrl_work.c"
}
trap cleanup EXIT

mkdir -p "$SHM"
echo "=== ENV & PRE-RUN STATE ==="
uname -srm
cat /proc/loadavg
ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 10
echo "CPU10 online: $(cat /sys/devices/system/cpu/cpu10/online 2>/dev/null || echo na)"
"$CLANG" --version | head -n 2
wc -l "$DIR/bench_7276.c"

echo "=== BUILD ==="
"$CLANG" $FLAGS "$DIR/bench_7276.c" -o "$DIR/bench_7276"
echo "=== .text.wf_daemon_diff SIZE & DISASM ==="
nm -S "$DIR/bench_7276" | grep wf_diff_scan_avx512 || true
objdump -d --disassemble=wf_diff_scan_avx512 "$DIR/bench_7276" | grep -E "wf_diff_scan_avx512|vpgather|vpermb|vpermd|vpcmpeqb" | head -n 40 || true
"$CLANG" $FLAGS -c "$DIR/bench_7276.c" -o "$SHM/bench_7276.o"
size -A "$SHM/bench_7276.o" | grep wf_daemon_diff || true

echo "=== STAGE INPUTS ==="
cp /var/lib/buster-9700x/corpora/preprocessor-391e729af658/sqlite/sqlite3.c "$SHM/sqlite3.c"
cp /var/lib/buster-9700x/corpora/preprocessor-391e729af658/sqlite/sqlite3.c "$DIR/sqlite3_work.c"
git --git-dir=/home/david/.cache/buster/ci/raddebugger.git show 5b0d5f67:src/raddbg/raddbg_views.c > "$SHM/raddbg_views.c"
cp "$SHM/raddbg_views.c" "$DIR/raddbg_views_work.c"
git --git-dir=/home/david/.cache/buster/ci/raddebugger.git show 5b0d5f67:src/dbg_engine/dbg_engine_ctrl.c > "$SHM/dbg_engine_ctrl.c"
cp "$SHM/dbg_engine_ctrl.c" "$DIR/dbg_engine_ctrl_work.c"
ls -la "$SHM/sqlite3.c" "$SHM/raddbg_views.c" "$SHM/dbg_engine_ctrl.c"

SQL_OBJ=2317312   # ~2.21 MiB sqlite3.o
RAD_OBJ=7927232   # ~7.56 MiB raddbg_main.o
RUN="taskset -c 2 $DIR/bench_7276"

echo "=== GATE A: sqlite3.c (9.51 MB) — btrfs page-cached source + /dev/shm .o ==="
for ev in 0 1; do
  echo "--- sqlite3 btrfs evict_l3=$ev ---"
  $RUN "$DIR/sqlite3_work.c" "$SHM/sqlite3.o" $SQL_OBJ 16384   0 $ev 31   # E2E kept MAP_SHARED 16K dirty
  $RUN "$DIR/sqlite3_work.c" "$SHM/sqlite3.o" $SQL_OBJ 65536   0 $ev 31   # E2E kept MAP_SHARED 64K dirty
  $RUN "$DIR/sqlite3_work.c" "$SHM/sqlite3.o" $SQL_OBJ 262144  0 $ev 31   # E2E kept MAP_SHARED 256K dirty
  $RUN "$DIR/sqlite3_work.c" "$SHM/sqlite3.o" $SQL_OBJ 786432  0 $ev 31   # E2E kept MAP_SHARED 768K tail (unfolded H1)
  $RUN "$DIR/sqlite3_work.c" "$SHM/sqlite3.o" $SQL_OBJ $SQL_OBJ 0 $ev 31  # E2E kept MAP_SHARED full 2.21M
  $RUN "$DIR/sqlite3_work.c" "$SHM/sqlite3.o" $SQL_OBJ 16384  1 $ev 31   # E2E dirty pwrite 16K
  $RUN "$DIR/sqlite3_work.c" "$SHM/sqlite3.o" $SQL_OBJ 65536  1 $ev 31   # E2E dirty pwrite 64K
  $RUN "$DIR/sqlite3_work.c" "$SHM/sqlite3.o" $SQL_OBJ 16384  2 $ev 31   # E2E mmap source pivot + kept MAP_SHARED 16K
  $RUN "$DIR/sqlite3_work.c" "$SHM/sqlite3.o" $SQL_OBJ 16384  3 $ev 31   # Breakdown: inotify + pread only
  $RUN "$DIR/sqlite3_work.c" "$SHM/sqlite3.o" $SQL_OBJ 16384  4 $ev 31   # Breakdown: wf_diff_scan_avx512 only
done

echo "=== GATE A (control): sqlite3.c on /dev/shm tmpfs source ==="
$RUN "$SHM/sqlite3.c" "$SHM/sqlite3.o" $SQL_OBJ 16384 0 0 31
$RUN "$SHM/sqlite3.c" "$SHM/sqlite3.o" $SQL_OBJ 16384 0 1 31
$RUN "$SHM/sqlite3.c" "$SHM/sqlite3.o" $SQL_OBJ 16384 2 0 31

echo "=== GATE B: raddbg_views.c (228 KiB) & dbg_engine_ctrl.c (291 KiB) — btrfs source + /dev/shm 7.56 MiB .o ==="
for ev in 0 1; do
  echo "--- raddbg_views.c (228 KiB) btrfs evict_l3=$ev ---"
  $RUN "$DIR/raddbg_views_work.c" "$SHM/raddbg.o" $RAD_OBJ 16384  0 $ev 51   # E2E kept MAP_SHARED 16K dirty
  $RUN "$DIR/raddbg_views_work.c" "$SHM/raddbg.o" $RAD_OBJ 65536  0 $ev 51   # E2E kept MAP_SHARED 64K dirty
  $RUN "$DIR/raddbg_views_work.c" "$SHM/raddbg.o" $RAD_OBJ 262144 0 $ev 51   # E2E kept MAP_SHARED 256K dirty
  $RUN "$DIR/raddbg_views_work.c" "$SHM/raddbg.o" $RAD_OBJ 524288 0 $ev 51   # E2E kept MAP_SHARED 512K dirty
  $RUN "$DIR/raddbg_views_work.c" "$SHM/raddbg.o" $RAD_OBJ $RAD_OBJ 0 $ev 31 # E2E kept MAP_SHARED full 7.56M
  $RUN "$DIR/raddbg_views_work.c" "$SHM/raddbg.o" $RAD_OBJ 16384  1 $ev 51   # E2E dirty pwrite 16K
  $RUN "$DIR/raddbg_views_work.c" "$SHM/raddbg.o" $RAD_OBJ 65536  1 $ev 51   # E2E dirty pwrite 64K
  $RUN "$DIR/dbg_engine_ctrl_work.c" "$SHM/raddbg.o" $RAD_OBJ 16384 0 $ev 51 # E2E 291 KiB unit + 16K dirty
  $RUN "$DIR/dbg_engine_ctrl_work.c" "$SHM/raddbg.o" $RAD_OBJ 65536 0 $ev 51 # E2E 291 KiB unit + 64K dirty
done

echo "=== GATE B FLUSH-ONLY BREAKDOWN (7.56 MiB /dev/shm .o): kept MAP_SHARED+utimensat vs pwrite vs fresh inode ==="
for ev in 0 1; do
  echo "--- flush-only evict_l3=$ev ---"
  $RUN "$DIR/raddbg_views_work.c" "$SHM/raddbg.o" $RAD_OBJ 16384   5 $ev 51   # kept MAP_SHARED + utimensat 16K
  $RUN "$DIR/raddbg_views_work.c" "$SHM/raddbg.o" $RAD_OBJ 65536   5 $ev 51   # kept MAP_SHARED + utimensat 64K
  $RUN "$DIR/raddbg_views_work.c" "$SHM/raddbg.o" $RAD_OBJ 262144  5 $ev 51   # kept MAP_SHARED + utimensat 256K
  $RUN "$DIR/raddbg_views_work.c" "$SHM/raddbg.o" $RAD_OBJ 524288  5 $ev 51   # kept MAP_SHARED + utimensat 512K
  $RUN "$DIR/raddbg_views_work.c" "$SHM/raddbg.o" $RAD_OBJ 1048576 5 $ev 31   # kept MAP_SHARED + utimensat 1MiB tail
  $RUN "$DIR/raddbg_views_work.c" "$SHM/raddbg.o" $RAD_OBJ 2097152 5 $ev 31   # kept MAP_SHARED + utimensat 2MiB tail (unfolded H1)
  $RUN "$DIR/raddbg_views_work.c" "$SHM/raddbg.o" $RAD_OBJ $RAD_OBJ 5 $ev 31  # kept MAP_SHARED + utimensat full 7.56M
  $RUN "$DIR/raddbg_views_work.c" "$SHM/raddbg.o" $RAD_OBJ 16384  6 $ev 51   # dirty pwrite 16K
  $RUN "$DIR/raddbg_views_work.c" "$SHM/raddbg.o" $RAD_OBJ 65536  6 $ev 51   # dirty pwrite 64K
  $RUN "$DIR/raddbg_views_work.c" "$SHM/raddbg.o" $RAD_OBJ 262144 6 $ev 51   # dirty pwrite 256K
  $RUN "$DIR/raddbg_views_work.c" "$SHM/raddbg.o" $RAD_OBJ $RAD_OBJ 7 $ev 15 # control: fresh tmpfs inode 7.56M
done

echo "=== POST-RUN STATE ==="
cat /proc/loadavg
ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 10
