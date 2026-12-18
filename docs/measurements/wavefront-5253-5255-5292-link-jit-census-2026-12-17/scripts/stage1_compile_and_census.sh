#!/usr/bin/env bash
# Stage 1: Compile all 7 corpora + c-testsuite 220 with stock & #5292 Wavefront,
# run #5292 relocation + #5255 external-symbol census, and verify 100% ELF & runtime parity
# across clang (ld.bfd / lld), buster-ld cold (stock & #5292), and buster-ld daemon (#4610).
set -euo pipefail
export LC_ALL=C

ROOT="$HOME/buster-fast-bench/census-5253-5255-5292"
CL="$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang"
LOCK="$HOME/buster-fast-bench/exclusive.sh"

SQL_DIR="/var/lib/buster-9700x/corpora/preprocessor-391e729af658/sqlite"
MUSL_CORPUS="/var/lib/buster-9700x/corpora/preprocessor-391e729af658"
MUSL_LIST="$HOME/buster-fast-bench/census-5321-5287/corpora/musl1336.list"
LUA_SRC="$HOME/buster-fast-bench/census-5321-5287/corpora/lua-5.4.8/src"
LUA_SCRIPTS="$HOME/buster-fast-bench/census-5321-5287/corpora/lua_scripts"
RAD_ROOT="$HOME/buster-fast-bench/census-5254-5282-5289/corpora/rad"
RAD_BUILD="$RAD_ROOT/raddebugger/build"
CTEST_DIR="$HOME/buster-fast-bench/4332-claude/build/c-testsuite/tests/single-exec"
C5288_WORK="$HOME/buster-fast-bench/census-5288/work"

export EXCLUSIVE_OWNER="antigravity-5253-5255-5292"
export EXCLUSIVE_LINK="https://github.com/buster14a/buster/issues/5292"

HLOG="$ROOT/raw/host_activity.txt"
WORK="$ROOT/work"
mkdir -p "$ROOT/raw/census" "$ROOT/raw/parity" "$WORK/obj_stock"/{lua,musl,ctest} "$WORK/obj_5292"/{lua,musl,ctest} "$WORK/exe"/{bfd_stock,bfd_5292,lld_stock,lld_5292,bld_stock,bld_5292,bld_daemon} "$WORK/rsp" "$WORK/fixtures" "$WORK/edit_src" "$WORK/edit_obj"
: > "$HLOG"

run_snap_locked() {
    local title="$1"; shift
    EXCLUSIVE_TITLE="census s1: $title" "$LOCK" timeout -k 5 180 bash -c '
      set -euo pipefail
      HLOG="$1"; TITLE="$2"; shift 2
      {
        echo "=== PRE [$TITLE] utc=$(date -u +%FT%TZ) cpu10=$(cat /sys/devices/system/cpu/cpu10/online 2>/dev/null || echo ?) gov=$(cat /sys/devices/system/cpu/cpu2/cpufreq/scaling_governor 2>/dev/null || echo ?) load=$(cat /proc/loadavg) ==="
        ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 8
      } >> "$HLOG"
      set +e
      "$@"
      rc=$?
      set -e
      {
        echo "=== POST [$TITLE] utc=$(date -u +%FT%TZ) load=$(cat /proc/loadavg) rc=$rc ==="
        ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 8
      } >> "$HLOG"
      exit "$rc"
    ' _ "$HLOG" "$title" "$@"
}

# Prepare fixtures
cp "$C5288_WORK/sqlite/smoke_min.sql" "$C5288_WORK/sqlite/smoke_claude.sql" "$C5288_WORK/sqlite/bench.sql" "$WORK/fixtures/"
cat > "$WORK/fixtures/unit_min.lua" <<'EOF'
local function add(a, b) return a + b end
print("ok", add(19, 23))
EOF
cat > "$WORK/fixtures/empty.c" <<'EOF'
int main(void) { return 0; }
EOF
cp "$C5288_WORK/rad/rad_server_c0" "$WORK/fixtures/rad_server_c0"
mkdir -p "$WORK/fixtures/win"
cp "$C5288_WORK/rad/win"/u*.obj "$WORK/fixtures/win/"

# Sorted Lua 33 list (all .c except luac.c)
find "$LUA_SRC" -maxdepth 1 -name '*.c' ! -name 'luac.c' | sort > "$WORK/fixtures/lua33.list"
echo "Lua units: $(wc -l < "$WORK/fixtures/lua33.list")"
cp "$MUSL_LIST" "$WORK/fixtures/musl1336.list"
echo "musl units: $(wc -l < "$WORK/fixtures/musl1336.list")"
find "$CTEST_DIR" -maxdepth 1 -name '*.c' | sort > "$WORK/fixtures/ctest220.list"
echo "ctest units: $(wc -l < "$WORK/fixtures/ctest220.list")"

SQL_FLAGS=(-I"$SQL_DIR" -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION)
LUA_FLAGS=(-std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -I"$LUA_SRC")
RAD_FLAGS=(
  -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES
  -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1
  '-DBUILD_GIT_HASH="5b0d5f6"'
  -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103
  -nostdinc -I../src -I../local
  -I../../headers/gui/freetype2 -I../../headers/gui/libpng16
  -isystem ../../headers/gui -isystem ../../headers/clang -isystem ../../headers/system
)
MUSL_FLAGS=(
  -w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700
  -I"$MUSL_CORPUS/libc/musl/arch/x86_64"
  -I"$MUSL_CORPUS/libc/musl/arch/generic"
  -I"$MUSL_CORPUS/musl-generated/obj/src/internal"
  -I"$MUSL_CORPUS/libc/musl/src/include"
  -I"$MUSL_CORPUS/libc/musl/src/internal"
  -I"$MUSL_CORPUS/musl-generated/obj/include"
  -I"$MUSL_CORPUS/libc/musl/include"
)

# 1. Build blake3 asm objects for RAD
run_snap_locked "compile blake3 asm" bash -c "
  set -euo pipefail
  for b in sse2 sse41 avx2 avx512; do
    '$CL' -c '$RAD_ROOT/raddebugger/src/third_party/blake3/blake3_'\"\$b\"'_x86-64_unix.S' -o '$WORK/fixtures/b3_'\"\$b\"'.o'
  done
"

# 2. Compile all 7 corpora + ctest + empty with stock & #5292 Wavefront
for tag in stock 5292; do
    WFCC="$ROOT/bin/buster-wf-cc-$tag"
    WF="$ROOT/bin/buster-wf-$tag"
    OD="$WORK/obj_$tag"
    run_snap_locked "compile sqlite+shell+empty ($tag)" bash -c "
      set -euo pipefail
      taskset -c 2 '$WFCC' -c -w ${SQL_FLAGS[*]} '$SQL_DIR/sqlite3.c' -o '$OD/sqlite3.o'
      taskset -c 2 '$WFCC' -c -w ${SQL_FLAGS[*]} '$SQL_DIR/shell.c' -o '$OD/shell.o'
      taskset -c 2 '$WFCC' -c -w '$WORK/fixtures/empty.c' -o '$OD/empty.o'
    "
    run_snap_locked "compile lua33 batch ($tag)" bash -c "
      set -euo pipefail
      mapfile -t LFILES < '$WORK/fixtures/lua33.list'
      cd '$OD/lua'
      taskset -c 2 '$WFCC' -c -w ${LUA_FLAGS[*]} \"\${LFILES[@]}\"
    "
    run_snap_locked "compile radbin+lnk+raddbg ($tag)" bash -c '
      set -euo pipefail
      WFCC="$1"; OD="$2"; RB="$3"; shift 3
      cd "$RB"
      taskset -c 2 "$WFCC" -c -w "$@" ../src/radbin/radbin_main.c -o "$OD/radbin.o"
      taskset -c 2 "$WFCC" -c -w "$@" ../src/linker/lnk.c -o "$OD/lnk.o"
      taskset -c 2 "$WFCC" -c -w "$@" ../src/raddbg/raddbg_main.c -o "$OD/raddbg.o"
    ' _ "$WFCC" "$OD" "$RAD_BUILD" "${RAD_FLAGS[@]}"
    run_snap_locked "compile musl 1336 batch ($tag)" bash -c "
      set -euo pipefail
      mapfile -t MFILES < '$WORK/fixtures/musl1336.list'
      cd '$OD/musl'
      taskset -c 2 '$WF' ${MUSL_FLAGS[*]} -c \"\${MFILES[@]}\"
    "
    run_snap_locked "compile ctest 220 batch ($tag)" bash -c "
      set -euo pipefail
      mapfile -t CFILES < '$WORK/fixtures/ctest220.list'
      cd '$OD/ctest'
      taskset -c 2 '$WFCC' -c -w \"\${CFILES[@]}\"
    "
done

# 3. Compile musl run-set harness (clang -O0)
cat > "$WORK/fixtures/musl_run.c" <<'EOF'
#include <stdio.h>
#include <stdint.h>
#include <stddef.h>
extern int strverscmp(const char*, const char*);
extern char* __crypt_sha256(const char*, const char*, char*);
extern void* bsearch(const void*, const void*, size_t, size_t, int(*)(const void*, const void*));
static int cmp_i(const void* a, const void* b) { int x=*(const int*)a, y=*(const int*)b; return (x>y)-(x<y); }
int main(void) {
    char out[256];
    const char* h = __crypt_sha256("wavefront-zen5", "$5$rounds=1000$saltsalt", out);
    int arr[8] = { 3, 7, 11, 19, 23, 31, 41, 59 };
    int key = 31;
    int* f = (int*)bsearch(&key, arr, 8, sizeof(int), cmp_i);
    printf("%s|%d|%d|%d\n", h ? h : "NULL", strverscmp("v1.10", "v1.2") > 0, strverscmp("a09", "a10") < 0, f ? *f : -1);
    return 0;
}
EOF
run_snap_locked "compile musl_run.o" "$CL" -O0 -w -c "$WORK/fixtures/musl_run.c" -o "$WORK/fixtures/musl_run.o"

# 4. Run #5292 relocation census across all 7 corpora + ctest 220 (stock vs 5292)
run_snap_locked "run wf_5292_census across all corpora" bash -c "
  set -euo pipefail
  CEN='$ROOT/bin/wf_5292_census'
  find '$WORK/obj_stock/lua' -name '*.o' | sort > '$WORK/fixtures/lua_obj_stock.list'
  find '$WORK/obj_5292/lua' -name '*.o' | sort > '$WORK/fixtures/lua_obj_5292.list'
  find '$WORK/obj_stock/musl' -name '*.o' | sort > '$WORK/fixtures/musl_obj_stock.list'
  find '$WORK/obj_5292/musl' -name '*.o' | sort > '$WORK/fixtures/musl_obj_5292.list'
  find '$WORK/obj_stock/ctest' -name '*.o' | sort > '$WORK/fixtures/ctest_obj_stock.list'
  find '$WORK/obj_5292/ctest' -name '*.o' | sort > '$WORK/fixtures/ctest_obj_5292.list'

  {
    \"\$CEN\" --header --label raddbg_stock '$WORK/obj_stock/raddbg.o'
    \"\$CEN\" --label radbin_stock '$WORK/obj_stock/radbin.o'
    \"\$CEN\" --label lnk_stock '$WORK/obj_stock/lnk.o'
    \"\$CEN\" --label sqlite3_stock '$WORK/obj_stock/sqlite3.o'
    \"\$CEN\" --label shell_stock '$WORK/obj_stock/shell.o'
    \"\$CEN\" --label lua33_stock --list '$WORK/fixtures/lua_obj_stock.list'
    \"\$CEN\" --label musl1336_stock --list '$WORK/fixtures/musl_obj_stock.list'
    \"\$CEN\" --label ctest220_stock --list '$WORK/fixtures/ctest_obj_stock.list'
    \"\$CEN\" --label raddbg_5292 '$WORK/obj_5292/raddbg.o'
    \"\$CEN\" --label radbin_5292 '$WORK/obj_5292/radbin.o'
    \"\$CEN\" --label lnk_5292 '$WORK/obj_5292/lnk.o'
    \"\$CEN\" --label sqlite3_5292 '$WORK/obj_5292/sqlite3.o'
    \"\$CEN\" --label shell_5292 '$WORK/obj_5292/shell.o'
    \"\$CEN\" --label lua33_5292 --list '$WORK/fixtures/lua_obj_5292.list'
    \"\$CEN\" --label musl1336_5292 --list '$WORK/fixtures/musl_obj_5292.list'
    \"\$CEN\" --label ctest220_5292 --list '$WORK/fixtures/ctest_obj_5292.list'
  } > '$ROOT/raw/census/reloc_census_all7.tsv'

  # #5255 external symbol / JIT boundary census on each linked program
  {
    \"\$CEN\" --label empty --jit-boundary --ext-out '$ROOT/raw/census/ext_empty.tsv' '$WORK/obj_stock/empty.o' >/dev/null
    \"\$CEN\" --label sqlite3_shell --jit-boundary --ext-out '$ROOT/raw/census/ext_sqlite3_shell.tsv' '$WORK/obj_stock/sqlite3.o' '$WORK/obj_stock/shell.o' >/dev/null
    \"\$CEN\" --label lua33 --jit-boundary --ext-out '$ROOT/raw/census/ext_lua33.tsv' --list '$WORK/fixtures/lua_obj_stock.list' >/dev/null
    \"\$CEN\" --label radbin --jit-boundary --ext-out '$ROOT/raw/census/ext_radbin.tsv' '$WORK/obj_stock/radbin.o' '$WORK/fixtures/b3_sse2.o' '$WORK/fixtures/b3_sse41.o' '$WORK/fixtures/b3_avx2.o' '$WORK/fixtures/b3_avx512.o' >/dev/null
    \"\$CEN\" --label lnk --jit-boundary --ext-out '$ROOT/raw/census/ext_lnk.tsv' '$WORK/obj_stock/lnk.o' '$WORK/fixtures/b3_sse2.o' '$WORK/fixtures/b3_sse41.o' '$WORK/fixtures/b3_avx2.o' '$WORK/fixtures/b3_avx512.o' >/dev/null
    \"\$CEN\" --label raddbg --jit-boundary --ext-out '$ROOT/raw/census/ext_raddbg.tsv' '$WORK/obj_stock/raddbg.o' '$WORK/fixtures/b3_sse2.o' '$WORK/fixtures/b3_sse41.o' '$WORK/fixtures/b3_avx2.o' '$WORK/fixtures/b3_avx512.o' >/dev/null
    \"\$CEN\" --label ctest_00001 --jit-boundary --ext-out '$ROOT/raw/census/ext_ctest_00001.tsv' '$WORK/obj_stock/ctest/00001.o' >/dev/null
    \"\$CEN\" --label ctest_00100 --jit-boundary --ext-out '$ROOT/raw/census/ext_ctest_00100.tsv' '$WORK/obj_stock/ctest/00100.o' >/dev/null
  } 2> '$ROOT/raw/census/jit_boundary.tsv'
"

cat "$ROOT/raw/census/reloc_census_all7.tsv"
echo "=== JIT BOUNDARY ==="
cat "$ROOT/raw/census/jit_boundary.tsv"
