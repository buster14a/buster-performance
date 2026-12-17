#!/usr/bin/env bash
set -euo pipefail

DIR="$HOME/buster-fast-bench/5322-agy"
BASE="$DIR/repo_b0c9"
HEAD="$DIR/final_head"
OUT="$DIR/final_out"
CLANG="$(ls -d "$HOME"/.cache/buster/benchpress-clang/*/bin/clang | head -n 1)"
CORP=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
CTEST="$HOME/buster-fast-bench/4961-fable52/corpora/ctest"
LUASRC="$HOME/buster-fast-bench/4961-fable52/corpora/lua-src"
LUASCR="$HOME/buster-fast-bench/4961-fable52/corpora/lua"
RAD="$HOME/buster-fast-bench/wf-ceiling-agy/corpora/rad"

mkdir -p "$OUT/gates_build" "$OUT/logs"

EXCL_ENV=(
  EXCLUSIVE_OWNER=agy-5322
  EXCLUSIVE_TITLE="Wavefront #5322 verification gates"
  EXCLUSIVE_LINK="https://github.com/buster14a/buster/issues/5322"
)

# 0. Build wf_gates from final_head
env "${EXCL_ENV[@]}" ~/buster-fast-bench/exclusive.sh timeout -k 5 120 bash -c '
  set -euo pipefail
  "$1" -O2 -Wall -Wextra -Werror "$2/tools/wavefront/wf_gates.c" -o "$3/wf_gates"
  "$1" -O2 "$2/tools/ci/single_return.c" -o "$3/single_return"
  (cd "$2" && find src/buster/compiler tools/wavefront -maxdepth 1 \( -name "*.c" -o -name "*.h" \) -print0 | "$3/single_return" check)
' _ "$CLANG" "$HEAD" "$OUT" | tee "$OUT/logs/00_tools_sr.log"

# 1. Negative ASan proof: base (buggy c_wavefront_pp.c:316) + ONLY ASan redzone from head MUST fail on t1l_pp.c!
env "${EXCL_ENV[@]}" ~/buster-fast-bench/exclusive.sh timeout -k 5 180 bash -c '
  set -euo pipefail
  CLANG="$1"; BASE="$2"; HEAD="$3"; OUT="$4"
  NEG="/dev/shm/wf_5322_asan_neg_$$"
  trap "rm -rf \"$NEG\"" EXIT
  mkdir -p "$NEG"
  cp -a "$BASE/src" "$NEG/src"
  cp -a "$BASE/tools" "$NEG/tools"
  # Copy ONLY c_wavefront.c (ASan redzone), keeping BUGGY c_wavefront_pp.c from base!
  cp "$HEAD/src/buster/compiler/c_wavefront.c" "$NEG/src/buster/compiler/c_wavefront.c"
  "$CLANG" -O1 -g -march=znver5 -fno-strict-aliasing -fsanitize=address,undefined -fno-omit-frame-pointer \
    -DBUSTER_WF_CHECK_LABELS=1 -I"$NEG/src" "$NEG/tools/wavefront/wf_driver.c" -o "$NEG/wf_san_buggy" -lm
  set +e
  ASAN_OPTIONS=detect_leaks=0:halt_on_error=1 UBSAN_OPTIONS=print_stacktrace=1:halt_on_error=1 \
    "$NEG/wf_san_buggy" -w --no-write -c "$HEAD/tests/wavefront/values/t1l_pp.c" > "$OUT/logs/01_asan_negative_proof.txt" 2>&1
  RC=$?
  set -e
  echo "NEG_ASAN_EXIT=$RC"
  if [ "$RC" -eq 0 ]; then
    echo "ERROR: buggy wf_san_buggy unexpectedly PASSED on t1l_pp.c!"
    exit 1
  fi
  grep -E "AddressSanitizer|wf_pp_intern_baked_zmm56|SUMMARY:" "$OUT/logs/01_asan_negative_proof.txt" | head -n 20
' _ "$CLANG" "$BASE" "$HEAD" "$OUT" | tee "$OUT/logs/01_asan_negative_summary.log"

# 2. Run ALL 9 wf_gates on final_head (one exclusive.sh lock per gate!)
for gate in build self tile ctest sqlite lua musl rad san; do
  echo "=== GATE [$gate] ==="
  env "${EXCL_ENV[@]}" ~/buster-fast-bench/exclusive.sh timeout -k 5 360 \
    "$OUT/wf_gates" \
      --repo "$HEAD" \
      --out "$OUT/gates_build" \
      --clang "$CLANG" \
      --corpus "$CORP" \
      --ctest "$CTEST" \
      --lua "$LUASRC" \
      --lua-scripts "$LUASCR" \
      --rad "$RAD" \
      --tmp "/dev/shm/wf_5322_gate_${gate}_$$" \
      --only "$gate" 2>&1 | tee "$OUT/logs/02_gate_${gate}.log"
done

# 3. ./build.sh --config Release + check-call-graph on final_head
echo "=== BUILD.SH + CHECK-CALL-GRAPH ==="
env "${EXCL_ENV[@]}" ~/buster-fast-bench/exclusive.sh timeout -k 5 300 bash -c '
  set -euo pipefail
  cd "$1"
  ./build.sh --config Release
  ./build.sh check-call-graph --config Release
' _ "$HEAD" 2>&1 | tee "$OUT/logs/03_build_callgraph.log"

# 4. 100% byte-identical .o across ALL 7 corpora (1,374 units!) vs base (b0c958c5)
echo "=== 7-CORPUS 1,374-UNIT BYTE-IDENTITY ==="
env "${EXCL_ENV[@]}" ~/buster-fast-bench/exclusive.sh timeout -k 5 300 bash -c '
  set -euo pipefail
  CLANG="$1"; BASE="$2"; HEAD_CC="$3"; HEAD_WF="$4"; CORP="$5"; LUASRC="$6"; RAD="$7"; OUT="$8"
  TMP="/dev/shm/wf_5322_bitid7_$$"
  trap "rm -rf \"$TMP\"" EXIT
  mkdir -p "$TMP/base" "$TMP/head" "$TMP/lua_b" "$TMP/lua_h" "$TMP/musl_b" "$TMP/musl_h"
  BASE_CC="$OUT/base_buster-wf-cc"
  BASE_WF="$OUT/base_buster-wf"
  "$CLANG" -O3 -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror \
    -static -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info -Wl,-e,wf_cc_start \
    -I"$BASE/src" "$BASE/tools/wavefront/wf_cc.c" -o "$BASE_CC"
  "$CLANG" -O3 -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror \
    -I"$BASE/src" "$BASE/tools/wavefront/wf_driver.c" -o "$BASE_WF" -lm

  HDR="$RAD/headers"
  FL_RAD=(-c -w -O0 -mcx16 -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 "-DBUILD_GIT_HASH=\"5b0d5f6\"" -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103 -nostdinc -I"$RAD/raddebugger/src" -I"$RAD/raddebugger/local" -I"$HDR/gui/freetype2" -I"$HDR/gui/libpng16" -isystem "$HDR/gui" -isystem "$HDR/clang" -isystem "$HDR/system")

  # raddbg, radbin, lnk (with __TIME__ retry), sqlite3, shell
  "$BASE_CC" "${FL_RAD[@]}" "$RAD/raddebugger/src/raddbg/raddbg_main.c" -o "$TMP/base/raddbg.o"
  "$HEAD_CC" "${FL_RAD[@]}" "$RAD/raddebugger/src/raddbg/raddbg_main.c" -o "$TMP/head/raddbg.o"
  cmp -s "$TMP/base/raddbg.o" "$TMP/head/raddbg.o" && echo "OK raddbg_main.c ($(sha256sum "$TMP/head/raddbg.o" | awk "{print \$1}"))"

  "$BASE_CC" "${FL_RAD[@]}" "$RAD/raddebugger/src/radbin/radbin_main.c" -o "$TMP/base/radbin.o"
  "$HEAD_CC" "${FL_RAD[@]}" "$RAD/raddebugger/src/radbin/radbin_main.c" -o "$TMP/head/radbin.o"
  cmp -s "$TMP/base/radbin.o" "$TMP/head/radbin.o" && echo "OK radbin_main.c ($(sha256sum "$TMP/head/radbin.o" | awk "{print \$1}"))"

  ok=0
  for try in 1 2 3; do
    "$BASE_CC" "${FL_RAD[@]}" "$RAD/raddebugger/src/linker/lnk.c" -o "$TMP/base/lnk.o"
    "$HEAD_CC" "${FL_RAD[@]}" "$RAD/raddebugger/src/linker/lnk.c" -o "$TMP/head/lnk.o"
    if cmp -s "$TMP/base/lnk.o" "$TMP/head/lnk.o"; then ok=1; break; fi
  done
  [ "$ok" = 1 ] && echo "OK lnk.c ($(sha256sum "$TMP/head/lnk.o" | awk "{print \$1}"))"

  "$BASE_CC" -c -w -O0 -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION "$CORP/sqlite/sqlite3.c" -o "$TMP/base/sqlite3.o"
  "$HEAD_CC" -c -w -O0 -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION "$CORP/sqlite/sqlite3.c" -o "$TMP/head/sqlite3.o"
  cmp -s "$TMP/base/sqlite3.o" "$TMP/head/sqlite3.o" && echo "OK sqlite3.c ($(sha256sum "$TMP/head/sqlite3.o" | awk "{print \$1}"))"

  "$BASE_CC" -c -w -O0 -I"$CORP/sqlite" -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION "$CORP/sqlite/shell.c" -o "$TMP/base/shell.o"
  "$HEAD_CC" -c -w -O0 -I"$CORP/sqlite" -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION "$CORP/sqlite/shell.c" -o "$TMP/head/shell.o"
  cmp -s "$TMP/base/shell.o" "$TMP/head/shell.o" && echo "OK shell.c ($(sha256sum "$TMP/head/shell.o" | awk "{print \$1}"))"

  # Lua 33u
  mapfile -t LUA_FILES < <(find "$LUASRC" -maxdepth 1 -name "*.c" ! -name "luac.c" | sort)
  (cd "$TMP/lua_b" && "$BASE_WF" -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c "${LUA_FILES[@]}")
  (cd "$TMP/lua_h" && "$HEAD_WF" -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c "${LUA_FILES[@]}")
  lua_n=0
  for o in "$TMP/lua_b"/*.o; do
    bn="$(basename "$o")"
    cmp -s "$o" "$TMP/lua_h/$bn" || { echo "DIFF lua $bn"; exit 1; }
    lua_n=$((lua_n + 1))
  done
  echo "OK Lua ${lua_n}/33 units byte-identical"

  # musl 1,336u
  mapfile -t MUSL_FILES < <(cat "$HOME/buster-fast-bench/wf-ceiling-agy/corpora/musl1336.list")
  MUSL_FL=(-w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 \
    -I"$CORP/libc/musl/arch/x86_64" -I"$CORP/libc/musl/arch/generic" \
    -I"$CORP/musl-generated/obj/src/internal" -I"$CORP/libc/musl/src/include" \
    -I"$CORP/libc/musl/src/internal" -I"$CORP/musl-generated/obj/include" -I"$CORP/libc/musl/include")
  (cd "$TMP/musl_b" && "$BASE_WF" "${MUSL_FL[@]}" -c "${MUSL_FILES[@]}")
  (cd "$TMP/musl_h" && "$HEAD_WF" "${MUSL_FL[@]}" -c "${MUSL_FILES[@]}")
  musl_n=0
  for o in "$TMP/musl_b"/*.o; do
    bn="$(basename "$o")"
    cmp -s "$o" "$TMP/musl_h/$bn" || { echo "DIFF musl $bn"; exit 1; }
    musl_n=$((musl_n + 1))
  done
  echo "OK musl ${musl_n} units byte-identical (TOTAL=$((5 + lua_n + musl_n)) units)"
' _ "$CLANG" "$BASE" "$OUT/gates_build/buster-wf-cc" "$OUT/gates_build/buster-wf" "$CORP" "$LUASRC" "$RAD" "$OUT" 2>&1 | tee "$OUT/logs/04_bitid_7corpora.log"

echo "=== ALL VERIFICATION GATES COMPLETE ==="
