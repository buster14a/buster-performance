#!/usr/bin/env bash
set -euo pipefail

DIR="$HOME/buster-fast-bench/5315-agy"
BASE="$DIR/bin/buster-wf-cc-base"
HEAD="$DIR/bin/buster-wf-cc-head"
WFB="$DIR/bin/wf_bench"
CLANG="$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang"
CORP=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
SPEEDTEST="$HOME/buster-fast-bench/wf-ceiling-agy/corpora/speedtest1.c"
LUA_LIST="$HOME/buster-fast-bench/wf-ceiling-agy/corpora/lua33.list"
LUA_SCRIPTS="$HOME/buster-fast-bench/4961-fable52/corpora/lua"
RAD="$HOME/buster-fast-bench/wf-ceiling-agy/corpora/rad/raddebugger"
HDR="$HOME/buster-fast-bench/wf-ceiling-agy/corpora/rad/headers"
RES="$DIR/results/runtime_ab"
TMP="/dev/shm/wf_5315_rt_$$"

mkdir -p "$RES" "$TMP"
trap 'rm -rf "$TMP"' EXIT

EXCL_ENV=(
  EXCLUSIVE_OWNER=agy-5315
  EXCLUSIVE_TITLE="Wavefront #5315 Phase C.2 runtime A/B (<=2% gate)"
  EXCLUSIVE_LINK="https://github.com/buster14a/buster/issues/5315"
)

# Hold 1: Build all 4 runtime benchmark binary pairs (base vs head) and verify outputs byte-equal
env "${EXCL_ENV[@]}" ~/buster-fast-bench/exclusive.sh timeout -k 5 180 bash -c '
  set -euo pipefail
  BASE="$1"; HEAD="$2"; CLANG="$3"; CORP="$4"; SPEEDTEST="$5"; LUA_LIST="$6"; LUA_SCRIPTS="$7"; RAD="$8"; HDR="$9"; TMP="${10}"; RES="${11}"

  echo "=== Building SQLite speedtest1 (base vs head) ==="
  for arm in base head; do
    cc=$([ "$arm" = base ] && echo "$BASE" || echo "$HEAD")
    "$cc" -w -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_ENABLE_RTREE -I"$CORP/sqlite" "$CORP/sqlite/sqlite3.c" -o "$TMP/sqlite3_${arm}.o"
    "$cc" -w -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_ENABLE_RTREE -I"$CORP/sqlite" "$SPEEDTEST" -o "$TMP/speedtest1_${arm}.o"
    "$CLANG" -no-pie "$TMP/sqlite3_${arm}.o" "$TMP/speedtest1_${arm}.o" -lm -ldl -lpthread -o "$TMP/speedtest1_${arm}"
  done
  cmp -s "$TMP/sqlite3_base.o" "$TMP/sqlite3_head.o" && echo "speedtest1 sqlite3.o: BYTE-IDENTICAL" || echo "speedtest1 sqlite3.o: CHANGED"
  cmp -s "$TMP/speedtest1_base.o" "$TMP/speedtest1_head.o" && echo "speedtest1.o: BYTE-IDENTICAL" || echo "speedtest1.o: CHANGED"
  "$TMP/speedtest1_base" --size 10 --memdb >/dev/null && echo "speedtest1 smoke PASS"

  echo "=== Building Lua 5.4.8 (base vs head) ==="
  mapfile -t LFILES < "$LUA_LIST"
  for arm in base head; do
    cc=$([ "$arm" = base ] && echo "$BASE" || echo "$HEAD")
    mkdir -p "$TMP/lua_${arm}"
    (cd "$TMP/lua_${arm}" && "$cc" -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c "${LFILES[@]}")
    "$CLANG" -no-pie "$TMP/lua_${arm}"/*.o -lm -ldl -o "$TMP/lua_${arm}_bin"
  done
  diff -rq "$TMP/lua_base" "$TMP/lua_head" && echo "lua33 objects: BYTE-IDENTICAL"
  cat > "$TMP/lua_suite.lua" << EOF
for rep = 1, 8 do
  for _, name in ipairs({"arithmetic", "calls", "closures", "strings", "tables"}) do
    dofile("$LUA_SCRIPTS/" .. name .. ".lua")
  end
end
EOF
  "$TMP/lua_base_bin" "$TMP/lua_suite.lua" > "$TMP/lua_base.out"
  "$TMP/lua_head_bin" "$TMP/lua_suite.lua" > "$TMP/lua_head.out"
  cmp -s "$TMP/lua_base.out" "$TMP/lua_head.out" && echo "lua suite output: BYTE-EQUAL"

  echo "=== Building radbin, radlink, and debug ELF input (base vs head) ==="
  RAD_ROOT="$HOME/buster-fast-bench/4961-fable52/corpora/rad"
  RAD_BUILD="$RAD_ROOT/raddebugger/build"
  B3_OBJS=()
  for b3 in sse2 sse41 avx2 avx512; do
    "$CLANG" -c "$RAD_ROOT/raddebugger/src/third_party/blake3/blake3_${b3}_x86-64_unix.S" -o "$TMP/b3_${b3}.o"
    B3_OBJS+=("$TMP/b3_${b3}.o")
  done
  RAD_FLAGS=(-c -w -O0 -g -mcx16 -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES
    -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1
    -DBUILD_GIT_HASH=\"5b0d5f6\" -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103
    -nostdinc -I../src -I../local -I../../headers/gui/freetype2 -I../../headers/gui/libpng16
    -isystem ../../headers/gui -isystem ../../headers/clang -isystem ../../headers/system)
  for arm in base head; do
    cc=$([ "$arm" = base ] && echo "$BASE" || echo "$HEAD")
    (cd "$RAD_BUILD" && "$cc" "${RAD_FLAGS[@]}" ../src/radbin/radbin_main.c -o "$TMP/radbin_${arm}.o")
    "$CLANG" -no-pie -Wl,--start-group "$TMP/radbin_${arm}.o" "${B3_OBJS[@]}" -latomic -Wl,--end-group -lpthread -lm -lrt -ldl -o "$TMP/radbin_${arm}"
    (cd "$RAD_BUILD" && "$cc" "${RAD_FLAGS[@]}" ../src/linker/lnk.c -o "$TMP/radlink_${arm}.o")
    "$CLANG" -no-pie -Wl,--start-group "$TMP/radlink_${arm}.o" "${B3_OBJS[@]}" -latomic -Wl,--end-group -lpthread -lm -lrt -ldl -o "$TMP/radlink_${arm}"
  done
  # Build a debug-info ELF target for radbin --rdi (same input for both arms)
  (cd "$RAD_BUILD" && "$CLANG" "${RAD_FLAGS[@]}" ../src/radbin/radbin_main.c -o "$TMP/radbin_dbg_input.o")
  "$CLANG" -no-pie -Wl,--start-group "$TMP/radbin_dbg_input.o" "${B3_OBJS[@]}" -latomic -Wl,--end-group -lpthread -lm -lrt -ldl -o "$TMP/radbin_dbg_input"
  "$TMP/radbin_base" --rdi "$TMP/radbin_dbg_input" --out:"$TMP/rb_base.rdi" --thread_count:1 >/dev/null 2>&1
  "$TMP/radbin_head" --rdi "$TMP/radbin_dbg_input" --out:"$TMP/rb_head.rdi" --thread_count:1 >/dev/null 2>&1
  cmp -s "$TMP/rb_base.rdi" "$TMP/rb_head.rdi" && echo "radbin --rdi output: BYTE-EQUAL ($(stat -c%s "$TMP/rb_head.rdi") B)"

  # Build 24 Windows COFF objects for radlink /BREPRO benchmark (no libc calls under /NODEFAULTLIB)
  mkdir -p "$TMP/win_objs"
  for u in $(seq 0 21); do
    cat > "$TMP/win_objs/u${u}.c" << EOF
struct S${u} { int a; int b; };
int chain${u}(int x) {
  struct S${u} s = { x + $((u + 1)), x ^ $((u * 17 + 5)) };
  return s.a * 3 + s.b;
}
EOF
    "$CLANG" --target=x86_64-pc-windows-msvc -c -O0 -g -gcodeview -fno-builtin -fno-stack-protector -w "$TMP/win_objs/u${u}.c" -o "$TMP/win_objs/u${u}.obj"
  done
  {
    for u in $(seq 0 21); do echo "int chain${u}(int);"; done
    echo "int mainCRTStartup(void) { int t = 1;"
    for u in $(seq 0 21); do echo "  t += chain${u}(t);"; done
    echo "  return t & 0xff; }"
  } > "$TMP/win_objs/u22.c"
  echo "int _fltused = 0;" > "$TMP/win_objs/u23.c"
  "$CLANG" --target=x86_64-pc-windows-msvc -c -O0 -g -gcodeview -fno-builtin -fno-stack-protector -w "$TMP/win_objs/u22.c" -o "$TMP/win_objs/u22.obj"
  "$CLANG" --target=x86_64-pc-windows-msvc -c -O0 -g -gcodeview -fno-builtin -fno-stack-protector -w "$TMP/win_objs/u23.c" -o "$TMP/win_objs/u23.obj"
  (cd "$TMP/win_objs" && "$TMP/radlink_base" /BREPRO /NODEFAULTLIB /ENTRY:mainCRTStartup /SUBSYSTEM:CONSOLE /DEBUG:FULL /RAD_DEBUG /RAD_WORKERS:1 /OUT:windows.exe u*.obj >/dev/null 2>&1)
  cp "$TMP/win_objs/windows.exe" "$TMP/win_base.exe"
  cp "$TMP/win_objs/windows.rdi" "$TMP/win_base.rdi"
  (cd "$TMP/win_objs" && "$TMP/radlink_head" /BREPRO /NODEFAULTLIB /ENTRY:mainCRTStartup /SUBSYSTEM:CONSOLE /DEBUG:FULL /RAD_DEBUG /RAD_WORKERS:1 /OUT:windows.exe u*.obj >/dev/null 2>&1)
  cmp -s "$TMP/win_base.exe" "$TMP/win_objs/windows.exe" && cmp -s "$TMP/win_base.rdi" "$TMP/win_objs/windows.rdi" && echo "radlink PE+RDI output: BYTE-EQUAL ($(stat -c%s "$TMP/win_objs/windows.exe") B / $(stat -c%s "$TMP/win_objs/windows.rdi") B)"

  sha256sum "$TMP/sqlite3_base.o" "$TMP/sqlite3_head.o" "$TMP/speedtest1_base.o" "$TMP/speedtest1_head.o" "$TMP/radbin_base.o" "$TMP/radbin_head.o" "$TMP/radlink_base.o" "$TMP/radlink_head.o" > "$RES/objs.sha256"
  cat "$RES/objs.sha256"
' _ "$BASE" "$HEAD" "$CLANG" "$CORP" "$SPEEDTEST" "$LUA_LIST" "$LUA_SCRIPTS" "$RAD" "$HDR" "$TMP" "$RES"

# Hold 2: SQLite speedtest1 runtime A/B
echo "=== RUNTIME A/B: SQLite speedtest1 ==="
env "${EXCL_ENV[@]}" ~/buster-fast-bench/exclusive.sh timeout -k 5 120 bash -c '
  set -euo pipefail
  echo "[pre] loadavg=$(cat /proc/loadavg)"
  ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 6
  "$1" --cpu 2 --reps 11 --raw "$2/speedtest1.raw" --pair -- \
    base "$3/speedtest1_base" --size 15 --memdb ::: \
    head "$3/speedtest1_head" --size 15 --memdb | tee "$2/speedtest1.txt"
  echo "[post] loadavg=$(cat /proc/loadavg)"
' _ "$WFB" "$RES" "$TMP"

# Hold 3: Lua suite runtime A/B
echo "=== RUNTIME A/B: Lua suite ==="
env "${EXCL_ENV[@]}" ~/buster-fast-bench/exclusive.sh timeout -k 5 120 bash -c '
  set -euo pipefail
  echo "[pre] loadavg=$(cat /proc/loadavg)"
  ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 6
  "$1" --cpu 2 --reps 15 --raw "$2/lua_suite.raw" --pair -- \
    base "$3/lua_base_bin" "$3/lua_suite.lua" ::: \
    head "$3/lua_head_bin" "$3/lua_suite.lua" | tee "$2/lua_suite.txt"
  echo "[post] loadavg=$(cat /proc/loadavg)"
' _ "$WFB" "$RES" "$TMP"

# Hold 4: radbin --rdi runtime A/B
echo "=== RUNTIME A/B: radbin --rdi ==="
env "${EXCL_ENV[@]}" ~/buster-fast-bench/exclusive.sh timeout -k 5 120 bash -c '
  set -euo pipefail
  echo "[pre] loadavg=$(cat /proc/loadavg)"
  ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 6
  "$1" --cpu 2 --reps 15 --raw "$2/radbin.raw" --pair -- \
    base "$3/radbin_base" --rdi "$3/radbin_dbg_input" --out:"$3/rt_b.rdi" --thread_count:1 ::: \
    head "$3/radbin_head" --rdi "$3/radbin_dbg_input" --out:"$3/rt_h.rdi" --thread_count:1 | tee "$2/radbin.txt"
  echo "[post] loadavg=$(cat /proc/loadavg)"
' _ "$WFB" "$RES" "$TMP"

# Hold 5: radlink /BREPRO runtime A/B
echo "=== RUNTIME A/B: radlink /BREPRO ==="
env "${EXCL_ENV[@]}" ~/buster-fast-bench/exclusive.sh timeout -k 5 120 bash -c '
  set -euo pipefail
  echo "[pre] loadavg=$(cat /proc/loadavg)"
  ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 6
  cd "$3/win_objs"
  OBJS=(u*.obj)
  "$1" --cpu 2 --reps 15 --raw "$2/radlink.raw" --pair -- \
    base "$3/radlink_base" /BREPRO /NODEFAULTLIB /ENTRY:mainCRTStartup /SUBSYSTEM:CONSOLE /DEBUG:FULL /RAD_DEBUG /RAD_WORKERS:1 /OUT:rt_b.exe "${OBJS[@]}" ::: \
    head "$3/radlink_head" /BREPRO /NODEFAULTLIB /ENTRY:mainCRTStartup /SUBSYSTEM:CONSOLE /DEBUG:FULL /RAD_DEBUG /RAD_WORKERS:1 /OUT:rt_h.exe "${OBJS[@]}" | tee "$2/radlink.txt"
  echo "[post] loadavg=$(cat /proc/loadavg)"
' _ "$WFB" "$RES" "$TMP"

echo "=== PHASE C.2 RUNTIME A/B COMPLETE ==="
