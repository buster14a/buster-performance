#!/usr/bin/env bash
set -euo pipefail
ROOT="$HOME/buster-fast-bench/5099-opencode"
CORPUS="/var/lib/buster-9700x/corpora/preprocessor-391e729af658"
RAD="$HOME/buster-fast-bench/4961-neon/corpora/rad/raddebugger/build"
LUA="$HOME/buster-fast-bench/4961-neon/corpora/lua-5.4.8/src"
CTEST="$HOME/buster-fast-bench/4961-neon/corpora/c-testsuite/tests/single-exec"
RAD_FLAGS=(-c -w -O0 -g -mcx16 -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 "-DBUILD_GIT_HASH=\"5b0d5f6\"" -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103 -nostdinc -I../src -I../local -I../../headers/gui/freetype2 -I../../headers/gui/libpng16 -isystem ../../headers/gui -isystem ../../headers/clang -isystem ../../headers/system)
MUSL_FLAGS=(-w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 -I"$CORPUS/libc/musl/arch/x86_64" -I"$CORPUS/libc/musl/arch/generic" -I"$CORPUS/musl-generated/obj/src/internal" -I"$CORPUS/libc/musl/src/include" -I"$CORPUS/libc/musl/src/internal" -I"$CORPUS/musl-generated/obj/include" -I"$CORPUS/libc/musl/include" -c)

echo "=== Host snapshot (start) ==="
cat /proc/loadavg
ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 8

rm -rf /dev/shm/wf5099
mkdir -p /dev/shm/wf5099/{b_lua,h_lua,b_musl,h_musl,b_ct,h_ct}

echo "=== Bit-identical .o check across all 5 corpora (base vs head) ==="
for u in sqlite3 shell; do
  "$ROOT/bin/base/buster-wf-cc-p0" -c -w -I"$CORPUS/sqlite" "$CORPUS/sqlite/$u.c" -o "/dev/shm/wf5099/b_$u.o"
  "$ROOT/bin/head/buster-wf-cc-p0" -c -w -I"$CORPUS/sqlite" "$CORPUS/sqlite/$u.c" -o "/dev/shm/wf5099/h_$u.o"
  cmp "/dev/shm/wf5099/b_$u.o" "/dev/shm/wf5099/h_$u.o"
done
echo "[OK] SQLite (sqlite3.c, shell.c): bit-identical"

for u in metagen/metagen_main raddbg_server/raddbg_server_main radbin/radbin_main linker/lnk raddbg/raddbg_main; do
  bn=$(basename "$u")
  (cd "$RAD" && "$ROOT/bin/base/buster-wf-cc-p0" "${RAD_FLAGS[@]}" "../src/$u.c" -o "/dev/shm/wf5099/b_$bn.o")
  (cd "$RAD" && "$ROOT/bin/head/buster-wf-cc-p0" "${RAD_FLAGS[@]}" "../src/$u.c" -o "/dev/shm/wf5099/h_$bn.o")
  cmp "/dev/shm/wf5099/b_$bn.o" "/dev/shm/wf5099/h_$bn.o"
done
echo "[OK] RAD Debugger (5/5 unity builds): bit-identical"

mapfile -t LUA_FILES < <(ls "$LUA"/*.c | grep -v /luac.c | sort)
(cd /dev/shm/wf5099/b_lua && "$ROOT/bin/base/buster-wf-cc-p0" -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c "${LUA_FILES[@]}")
(cd /dev/shm/wf5099/h_lua && "$ROOT/bin/head/buster-wf-cc-p0" -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c "${LUA_FILES[@]}")
diff -rq /dev/shm/wf5099/b_lua /dev/shm/wf5099/h_lua
echo "[OK] Lua (${#LUA_FILES[@]} units): bit-identical"

mapfile -t MUSL_FILES < "$ROOT/musl_files.txt"
(cd /dev/shm/wf5099/b_musl && "$ROOT/bin/base/buster-wf-cc-p0" "${MUSL_FLAGS[@]}" "${MUSL_FILES[@]}")
(cd /dev/shm/wf5099/h_musl && "$ROOT/bin/head/buster-wf-cc-p0" "${MUSL_FLAGS[@]}" "${MUSL_FILES[@]}")
diff -rq /dev/shm/wf5099/b_musl /dev/shm/wf5099/h_musl
echo "[OK] musl (${#MUSL_FILES[@]} units): bit-identical"

mapfile -t CT_FILES < <(ls "$CTEST"/[0-9]*.c | sort)
(cd /dev/shm/wf5099/b_ct && "$ROOT/bin/base/buster-wf-cc-p0" -w -c "${CT_FILES[@]}")
(cd /dev/shm/wf5099/h_ct && "$ROOT/bin/head/buster-wf-cc-p0" -w -c "${CT_FILES[@]}")
diff -rq /dev/shm/wf5099/b_ct /dev/shm/wf5099/h_ct
echo "[OK] c-testsuite (${#CT_FILES[@]} units): bit-identical"

echo "=== --perf-stages 5 sqlite3.c (base) ==="
taskset -c 2 "$ROOT/bin/base/buster-wf" --perf-stages 5 "$CORPUS/sqlite/sqlite3.c" /dev/shm/wf5099/s.o -w -I"$CORPUS/sqlite" | tee "$ROOT/results/qual_stages_base_sqlite3.txt"
echo "=== --perf-stages 5 sqlite3.c (head) ==="
taskset -c 2 "$ROOT/bin/head/buster-wf" --perf-stages 5 "$CORPUS/sqlite/sqlite3.c" /dev/shm/wf5099/s.o -w -I"$CORPUS/sqlite" | tee "$ROOT/results/qual_stages_head_sqlite3.txt"

echo "=== --perf-stages 3 raddbg_main.c (base) ==="
(cd "$RAD" && taskset -c 2 "$ROOT/bin/base/buster-wf" --perf-stages 3 ../src/raddbg/raddbg_main.c /dev/shm/wf5099/r.o "${RAD_FLAGS[@]}") | tee "$ROOT/results/qual_stages_base_raddbg.txt"
echo "=== --perf-stages 3 raddbg_main.c (head) ==="
(cd "$RAD" && taskset -c 2 "$ROOT/bin/head/buster-wf" --perf-stages 3 ../src/raddbg/raddbg_main.c /dev/shm/wf5099/r.o "${RAD_FLAGS[@]}") | tee "$ROOT/results/qual_stages_head_raddbg.txt"

echo "=== Host snapshot (end) ==="
cat /proc/loadavg
ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 8
rm -rf /dev/shm/wf5099
