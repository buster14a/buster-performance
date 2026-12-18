#!/usr/bin/env bash
set -euo pipefail
BASE="$HOME/buster-fast-bench/census-5291-wf-watch"
SHM="/dev/shm/census_5291"
CLANG=$(ls -d ~/.cache/buster/benchpress-clang/*/bin/clang | head -n 1)
CORPUS="/var/lib/buster-9700x/corpora/preprocessor-391e729af658"
LUA_SRC="$HOME/buster-fast-bench/census-5321-5287/corpora/lua-5.4.8/src"
RAD_BUILD="$HOME/buster-fast-bench/census-5254-5282-5289/corpora/rad/raddebugger/build"
PB="$BASE/bin/part_b_checkout"
WB="$BASE/bin/warm_compile_bench"
PW="$BASE/bin/perf_wrap"
PF="$BASE/out/perf"
GR="$BASE/out/graph"
EV="cycles:u,cycles:k,instructions:u,minor-faults"

mkdir -p "$SHM/b_tmpfs" "$BASE/btrfs_work/b_btrfs" \
         "$SHM/b_warm_o" "$BASE/btrfs_work/b_warm_o" \
         "$SHM/b_race" "$BASE/btrfs_work/b_race" "$PF"

# 1. Rebuild updated part_b_checkout & warm_compile_bench
"$BASE/scripts/run_locked.sh" rebuild_part_b 60 bash -c "
  set -euo pipefail
  \"$CLANG\" -O3 -march=znver5 -Wall -Wextra -Werror -pthread \"$BASE/proto/part_b_checkout.c\" -o \"$PB\"
  \"$CLANG\" -O3 -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror -Wno-unused-function -pthread \
    -I\"$BASE/src/src\" -I\"$BASE/src/tools/wavefront\" \
    \"$BASE/proto/warm_compile_bench.c\" -o \"$WB\"
"

# 2. Part B.2: .o delivery floor on tmpfs and btrfs (distinct-inode overwrite + 100% parity)
"$BASE/scripts/run_locked.sh" part_b2_deliver_obj 120 bash -c "
  set -euo pipefail
  echo \"=== B.2 .o CACHE DELIVERY FLOOR (tmpfs & btrfs, CPU 2, distinct-inode overwrite, 100% parity) ===\"
  for target in lvm shell sqlite3 radbin raddbg; do
    ref=\"$SHM/ref_o/\${target}.o\"
    reps=31
    if [ \"\$target\" = \"raddbg\" ]; then reps=21; fi
    for fsp in \"tmpfs:$SHM/b_tmpfs\" \"btrfs:$BASE/btrfs_work/b_btrfs\"; do
      fs=\${fsp%%:*}
      wdir=\${fsp#*:}
      for meth in rename hardlink_atomic hardlink_unlink ficlone copy_file_range mem_write_trunc mem_write_atomic; do
        \"$PB\" deliver-obj \"\$target\" \"\$ref\" \"\$wdir\" \"\$fs\" \"\$meth\" \"\$reps\"
      done
    done
  done
" | tee "$BASE/out/part_b2_deliver_obj.log"

# 3. Part B.3a/b: Warm compile baseline on current origin/main (tmpfs & btrfs) + SHA-256 parity
"$BASE/scripts/run_locked.sh" part_b3_warm_base 120 bash -c "
  set -euo pipefail
  echo \"=== B.3a WARM COMPILE BASELINE ON origin/main (CPU 2, tmpfs & btrfs) ===\"
  LUA_FLAGS=(-w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX)
  SQL_FLAGS=(-w -I\"$CORPUS/sqlite\")
  RAD_FLAGS=(-w -O0 -g -mcx16 -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES \
    -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 \
    -DBUILD_GIT_HASH=\"\\\"5b0d5f6\\\"\" \
    -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103 \
    -nostdinc -I../src -I../local \
    -I../../headers/gui/freetype2 -I../../headers/gui/libpng16 \
    -isystem ../../headers/gui -isystem ../../headers/clang -isystem ../../headers/system)

  for fsp in \"tmpfs:$SHM/b_warm_o\" \"btrfs:$BASE/btrfs_work/b_warm_o\"; do
    fs=\${fsp%%:*}
    odir=\${fsp#*:}
    \"$PW\" 2 \"b3_warm_\${fs}_lvm\"     \"$PF/b3_warm_\${fs}_lvm.json\"     \"$EV\" taskset -c 2 \"$WB\" single \"lvm_\${fs}\"     31 -           \"\$odir/lvm.o\"     \"$LUA_SRC/lvm.c\"            \"\${LUA_FLAGS[@]}\"
    \"$PW\" 2 \"b3_warm_\${fs}_shell\"   \"$PF/b3_warm_\${fs}_shell.json\"   \"$EV\" taskset -c 2 \"$WB\" single \"shell_\${fs}\"   21 -           \"\$odir/shell.o\"   \"$CORPUS/sqlite/shell.c\"    \"\${SQL_FLAGS[@]}\"
    \"$PW\" 2 \"b3_warm_\${fs}_sqlite3\" \"$PF/b3_warm_\${fs}_sqlite3.json\" \"$EV\" taskset -c 2 \"$WB\" single \"sqlite3_\${fs}\" 15 -           \"\$odir/sqlite3.o\" \"$CORPUS/sqlite/sqlite3.c\"  \"\${SQL_FLAGS[@]}\"
    \"$PW\" 2 \"b3_warm_\${fs}_radbin\"  \"$PF/b3_warm_\${fs}_radbin.json\"  \"$EV\" taskset -c 2 \"$WB\" single \"radbin_\${fs}\"  15 \"$RAD_BUILD\" \"\$odir/radbin.o\"  \"../src/radbin/radbin_main.c\" \"\${RAD_FLAGS[@]}\"
    \"$PW\" 2 \"b3_warm_\${fs}_raddbg\"  \"$PF/b3_warm_\${fs}_raddbg.json\"  \"$EV\" taskset -c 2 \"$WB\" single \"raddbg_\${fs}\"  11 \"$RAD_BUILD\" \"\$odir/raddbg.o\"  \"../src/raddbg/raddbg_main.c\" \"\${RAD_FLAGS[@]}\"
  done

  echo \"=== B.3b SHA-256 PARITY CHECK (stock buster-wf-cc vs warm tmpfs vs warm btrfs vs delivered tmpfs/btrfs) ===\"
  for t in lvm shell sqlite3 radbin raddbg; do
    h_ref=\$(sha256sum \"$SHM/ref_o/\${t}.o\" | awk '{print \$1}')
    h_wt=\$(sha256sum \"$SHM/b_warm_o/\${t}.o\" | awk '{print \$1}')
    h_wb=\$(sha256sum \"$BASE/btrfs_work/b_warm_o/\${t}.o\" | awk '{print \$1}')
    h_dt=\$(sha256sum \"$SHM/b_tmpfs/out_\${t}.o\" | awk '{print \$1}')
    h_db=\$(sha256sum \"$BASE/btrfs_work/b_btrfs/out_\${t}.o\" | awk '{print \$1}')
    ok=PASS
    if [ \"\$h_ref\" != \"\$h_wt\" ] || [ \"\$h_ref\" != \"\$h_wb\" ] || [ \"\$h_ref\" != \"\$h_dt\" ] || [ \"\$h_ref\" != \"\$h_db\" ]; then
      ok=FAIL
    fi
    echo -e \"SHA256_PARITY\t\$t\t\$ok\t\$h_ref\"
  done
" | tee "$BASE/out/part_b3_warm_base.log"

# 4. Part B.3c: E2E AF_UNIX commit-time checkout (IPC + check + delivery)
"$BASE/scripts/run_locked.sh" part_b3_ipc_checkout 120 bash -c "
  set -euo pipefail
  echo \"=== B.3c E2E AF_UNIX COMMIT-TIME CHECKOUT (IPC + CHECK + DELIVERY, distinct-inode overwrite) ===\"
  for pair in \
    \"lvm:$GR/lua_md_tu_lvm_deps.txt\" \
    \"shell:$GR/sqlite_md_tu_shell_deps.txt\" \
    \"sqlite3:$GR/sqlite_md_tu_sqlite3_deps.txt\" \
    \"radbin:$GR/rad5_md_tu_radbin_deps.txt\" \
    \"raddbg:$GR/rad5_md_tu_raddbg_deps.txt\"; do
    t=\${pair%%:*}
    df=\${pair#*:}
    ref=\"$SHM/ref_o/\${t}.o\"
    reps=31
    if [ \"\$t\" = \"raddbg\" ]; then reps=21; fi
    \"$WB\" ipc-checkout \"\$t\" \"\$ref\" \"$SHM/b_tmpfs\" tmpfs inotify_drain rename           \"\$df\" \"\$reps\"
    \"$WB\" ipc-checkout \"\$t\" \"\$ref\" \"$SHM/b_tmpfs\" tmpfs inotify_drain hardlink_atomic  \"\$df\" \"\$reps\"
    \"$WB\" ipc-checkout \"\$t\" \"\$ref\" \"$SHM/b_tmpfs\" tmpfs inotify_drain mem_write_trunc  \"\$df\" \"\$reps\"
    \"$WB\" ipc-checkout \"\$t\" \"\$ref\" \"$SHM/b_tmpfs\" tmpfs statx_md      rename           \"\$df\" \"\$reps\"
    \"$WB\" ipc-checkout \"\$t\" \"\$ref\" \"$SHM/b_tmpfs\" tmpfs statx_md      mem_write_trunc  \"\$df\" \"\$reps\"
    \"$WB\" ipc-checkout \"\$t\" \"\$ref\" \"$BASE/btrfs_work/b_btrfs\" btrfs inotify_drain rename           \"\$df\" \"\$reps\"
    \"$WB\" ipc-checkout \"\$t\" \"\$ref\" \"$BASE/btrfs_work/b_btrfs\" btrfs inotify_drain hardlink_atomic  \"\$df\" \"\$reps\"
    \"$WB\" ipc-checkout \"\$t\" \"\$ref\" \"$BASE/btrfs_work/b_btrfs\" btrfs inotify_drain ficlone          \"\$df\" \"\$reps\"
    \"$WB\" ipc-checkout \"\$t\" \"\$ref\" \"$BASE/btrfs_work/b_btrfs\" btrfs inotify_drain mem_write_trunc  \"\$df\" \"\$reps\"
    \"$WB\" ipc-checkout \"\$t\" \"\$ref\" \"$BASE/btrfs_work/b_btrfs\" btrfs statx_md      ficlone          \"\$df\" \"\$reps\"
    \"$WB\" ipc-checkout \"\$t\" \"\$ref\" \"$BASE/btrfs_work/b_btrfs\" btrfs statx_md      mem_write_trunc  \"\$df\" \"\$reps\"
  done
" | tee "$BASE/out/part_b3_ipc_checkout.log"

# 5. Part B.4: Rapid double-save race stress test (tmpfs & btrfs, direct & atomic, 0 us & 100 us watcher lag)
"$BASE/scripts/run_locked.sh" part_b4_race 90 bash -c "
  set -euo pipefail
  echo \"=== B.4 RAPID DOUBLE-SAVE RACE STRESS TEST (2,000 ITERS EACH) ===\"
  for fsp in \"tmpfs:$SHM/b_race\" \"btrfs:$BASE/btrfs_work/b_race\"; do
    fs=\${fsp%%:*}
    wdir=\${fsp#*:}
    for sm in direct atomic; do
      for dly in 0 100; do
        \"$PB\" race-test \"\${fs}_\${sm}_dly\${dly}\" \"\$wdir\" \"\$sm\" 2000 \"\$dly\"
      done
    done
  done
" | tee "$BASE/out/part_b4_race.log"
