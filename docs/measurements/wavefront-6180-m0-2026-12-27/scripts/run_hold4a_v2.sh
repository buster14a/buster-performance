#!/usr/bin/env bash
set -euo pipefail
ROOT="$HOME/buster-fast-bench/6180-agy"
B="$ROOT/buster"
CLANG="$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang"
LLVM_BIN="$(dirname "$CLANG")"
HOST_FLAGS=$(cd "$B" && BUSTER_HOST_ARCH=znver5 ./build.sh print-host-flags | tr "\0" " ")
CC_COMPILE=$(awk '$1=="buster-cc" && $2=="compile" {for(i=3;i<=NF;i++) if($i!="-Werror") printf "%s ", $i}' "$B/src/buster/app/drivers.flags")
CC_LINK=$(awk '$1=="buster-cc" && $2=="link" {for(i=3;i<=NF;i++) printf "%s ", $i}' "$B/src/buster/app/drivers.flags")
BIN3="$ROOT/work/hold3_bins"
BIN4="$ROOT/work/hold4_bins"
OUT="$ROOT/results"
SQ="$ROOT/wavefront-inputs/corpus/sqlite/sqlite3.c"
mkdir -p "$BIN4" "$OUT"

build_e2e() {
  local name="$1" scale="$2"
  local D="$ROOT/work/h4src_$name"
  rm -rf "$D" && mkdir -p "$D/plain/src/buster" "$D/dbg/src/buster"
  for side in plain dbg; do
    cp -a "$B/src/buster/compiler" "$B/src/buster/app" "$D/$side/src/buster/"
    for f in "$B/src/buster"/*; do bn=$(basename "$f"); [ ! -e "$D/$side/src/buster/$bn" ] && ln -sf "$f" "$D/$side/src/buster/$bn" || true; done
  done
  python3 "$ROOT/work/scripts/apply_m0_e2e.py" plain "$D/plain" >/dev/null
  python3 "$ROOT/work/scripts/apply_m0_e2e.py" dbg_iovec "$D/dbg" >/dev/null
  "$CLANG" $HOST_FLAGS $CC_COMPILE -I"$D/plain/src" -I"$B/src" -c "$D/plain/src/buster/app/cc.c" -o "$D/cc_plain.o"
  "$CLANG" $HOST_FLAGS $CC_COMPILE -DM0_MOP_MODE=1 -DM0_PACK_LB=-1 -DM0_PACK_LR=6u -DM0_SCALE_161K="$scale" \
    -I"$D/dbg/src" -I"$B/src" -c "$D/dbg/src/buster/app/cc.c" -o "$D/cc_dbg_raw.o"
  nm --defined-only -f posix "$D/cc_dbg_raw.o" | awk '$1!="wf_cc_dbg_start_engine" && $1!~/^\./ {print $1, "wf_dbg_" $1}' > "$D/redef.txt"
  # Rename ALL non-wf_dbg .text* and .rodata* sections in cc_dbg_raw.o (especially .text.unlikely!)
  # so GNU ld NEVER hoists cc_dbg.o ahead of cc_plain.o!
  local RENAME_ARGS=()
  while read -r sec; do
    [ -z "$sec" ] && continue
    case "$sec" in
      .text) RENAME_ARGS+=(--rename-section "$sec=.text.wf_dbg_z_text") ;;
      .text.*) RENAME_ARGS+=(--rename-section "$sec=.text.wf_dbg_z_${sec#.text.}") ;;
      .rodata) RENAME_ARGS+=(--rename-section "$sec=.rodata.wf_dbg_z_rodata") ;;
      .rodata.*) RENAME_ARGS+=(--rename-section "$sec=.rodata.wf_dbg_z_${sec#.rodata.}") ;;
    esac
  done < <(readelf -SW "$D/cc_dbg_raw.o" | awk '$2 ~ /^\.(text|rodata)(\.|$)/ && $2 !~ /wf_dbg/ {print $2}')
  objcopy --redefine-syms="$D/redef.txt" "${RENAME_ARGS[@]}" "$D/cc_dbg_raw.o" "$D/cc_dbg.o"
  "$CLANG" "$D/cc_plain.o" "$D/cc_dbg.o" -o "$BIN4/$name" $CC_LINK
  rm -rf "$D"
  echo "BUILT $name ($(stat -c%s "$BIN4/$name") B)"
}

echo "=== 1. BUILD TWO-COPY E2E BINARIES IN PARALLEL (live / 161k / fold) ==="
build_e2e cc-e2e      0 &
build_e2e cc-e2e-161k 1 &
build_e2e cc-e2e-fold 2 &
wait

echo "=== 2. VERIFY ORDINARY COPY ADDRESSES, CODE & BYTE-IDENTICAL PLAIN OUTPUT ==="
{
  echo "--- Hot symbol layout in cc-e2e (plain first, wf_dbg_* strictly behind) ---"
  nm -n "$BIN4/cc-e2e" | grep -E " (wf_|wf_dbg_wf_)(lex_tile|intern_tile|pp_expand_raw_to_tile|lower_function|encode_flush|build_elf)$| wf_cc_dbg_start_engine$" || true
  echo "--- Hot function address comparison: cc-plain vs cc-e2e ---"
  for fn in wf_lex_tile wf_intern_tile wf_pp_expand_raw_to_tile wf_lower_function wf_encode_flush wf_build_elf; do
    a1=$(nm "$BIN3/cc-plain" | awk -v f="$fn" '$3==f && !d {print $1; d=1}')
    a2=$(nm "$BIN4/cc-e2e"  | awk -v f="$fn" '$3==f && !d {print $1; d=1}')
    # Compare instruction mnemonics/structure (strip disp32 RIP-rel targets to .rodata/.bss after .text)
    s1=$(nm -S "$BIN3/cc-plain" | awk -v f="$fn" '$4==f && !d {print $2; d=1}')
    s2=$(nm -S "$BIN4/cc-e2e"  | awk -v f="$fn" '$4==f && !d {print $2; d=1}')
    echo "  $fn: plain_addr=$a1 e2e_addr=$a2 addr_match=$([ "$a1" = "$a2" ] && echo EXACT || echo SHIFT) plain_sz=$s1 e2e_sz=$s2 sz_match=$([ "$s1" = "$s2" ] && echo EXACT || echo DIFF)"
  done
  rm -f /tmp/h4-p1.o /tmp/h4-p2.o /tmp/h4-d1.o /tmp/h4-d2.o /tmp/h4-d3.o
  "$BIN3/cc-plain" -w -c "$SQ" -o /tmp/h4-p1.o
  "$BIN4/cc-e2e" -w -c "$SQ" -o /tmp/h4-p2.o
  "$BIN4/cc-e2e" -g -w -c "$SQ" -o /tmp/h4-d1.o
  "$BIN4/cc-e2e-161k" -g -w -c "$SQ" -o /tmp/h4-d2.o
  "$BIN4/cc-e2e-fold" -g -w -c "$SQ" -o /tmp/h4-d3.o
  echo "  sqlite3.o plain     : $(stat -c%s /tmp/h4-p1.o) B  sha256=$(sha256sum /tmp/h4-p1.o | awk '{print $1}')"
  echo "  sqlite3.o e2e-plain : $(stat -c%s /tmp/h4-p2.o) B  sha256=$(sha256sum /tmp/h4-p2.o | awk '{print $1}')"
  echo "  sqlite3.o e2e-dbg   : $(stat -c%s /tmp/h4-d1.o) B  delta=$(($(stat -c%s /tmp/h4-d1.o) - $(stat -c%s /tmp/h4-p1.o))) B"
  echo "  sqlite3.o e2e-161k  : $(stat -c%s /tmp/h4-d2.o) B  delta=$(($(stat -c%s /tmp/h4-d2.o) - $(stat -c%s /tmp/h4-p1.o))) B"
  echo "  sqlite3.o e2e-fold  : $(stat -c%s /tmp/h4-d3.o) B  delta=$(($(stat -c%s /tmp/h4-d3.o) - $(stat -c%s /tmp/h4-p1.o))) B"
  cmp -s /tmp/h4-p1.o /tmp/h4-p2.o && echo "  PLAIN_OBJ_BYTE_IDENTICAL=PASS" || echo "  PLAIN_OBJ_BYTE_IDENTICAL=FAIL"
  rm -f /tmp/h4-p1.o /tmp/h4-p2.o /tmp/h4-d1.o /tmp/h4-d2.o /tmp/h4-d3.o
} | tee "$OUT/h4_two_copy_verify.txt"

echo "=== 3. SMALL-UNIT BATCHES (exact lua33 33u & musl1336 1336u + single-TU fixed cost) ==="
{
  LUA_DIR="$ROOT/wavefront-inputs/lua/src"
  mapfile -t LUA_SRCS < <(find "$LUA_DIR" -maxdepth 1 -name '*.c' ! -name 'luac.c' | sort)
  LUA_FLAGS=(-w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -I"$LUA_DIR" -c)
  echo "--- lua33 batch (${#LUA_SRCS[@]} units) ---"
  for mode in plain dbg; do
    flag=$([ "$mode" = dbg ] && echo "-g" || echo "-g0")
    rm -rf /tmp/h4-lua && mkdir -p /tmp/h4-lua
    echo "  [lua33 $mode NEW 1x]"
    (cd /tmp/h4-lua && taskset -c 2 /usr/bin/time -f "  TIME_${mode}_new real=%e user=%U sys=%S rss_kb=%M minflt=%R majflt=%F" \
      perf stat -e cycles,cycles:u,cycles:k,instructions,minor-faults \
      "$BIN4/cc-e2e" $flag "${LUA_FLAGS[@]}" "${LUA_SRCS[@]}" 2>&1) | grep -E "TIME_|cycles|instructions|minor-faults|seconds time elapsed"
    echo "  lua33_$mode total_o_bytes=$(du -sb /tmp/h4-lua | awk '{print $1}') count=$(ls /tmp/h4-lua/*.o | wc -l)"
    echo "  [lua33 $mode EXISTING 5x]"
    (cd /tmp/h4-lua && taskset -c 2 perf stat -r 5 -e cycles,cycles:u,cycles:k,instructions,minor-faults \
      "$BIN4/cc-e2e" $flag "${LUA_FLAGS[@]}" "${LUA_SRCS[@]}" 2>&1) | grep -E "cycles|instructions|minor-faults|seconds time elapsed"
    rm -rf /tmp/h4-lua
  done

  MUSL_ROOT="$ROOT/wavefront-inputs/corpus/libc/musl"
  MUSL_GEN="$ROOT/wavefront-inputs/corpus/musl-generated"
  mapfile -t MUSL_SRCS < <(python3 -c '
import os, sys
root = sys.argv[1]
parts = sorted(d for d in os.listdir(root) if os.path.isdir(os.path.join(root, d)))
seen, out = set(), []
for sub in ("/x86_64", ""):
    for p in parts:
        d = os.path.join(root, p) + sub
        if os.path.isdir(d):
            for f in sorted(os.listdir(d)):
                if f.endswith(".c") and f not in seen:
                    seen.add(f); out.append(os.path.join(d, f))
print("\n".join(out))
' "$MUSL_ROOT/src")
  MUSL_FLAGS=(-w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 \
    -I"$MUSL_ROOT/arch/x86_64" -I"$MUSL_ROOT/arch/generic" \
    -I"$MUSL_GEN/obj/src/internal" -I"$MUSL_ROOT/src/include" -I"$MUSL_ROOT/src/internal" \
    -I"$MUSL_GEN/obj/include" -I"$MUSL_ROOT/include" -c)
  echo "--- musl1336 batch (${#MUSL_SRCS[@]} units) ---"
  for mode in plain dbg; do
    flag=$([ "$mode" = dbg ] && echo "-g" || echo "-g0")
    rm -rf /tmp/h4-musl && mkdir -p /tmp/h4-musl
    echo "  [musl1336 $mode NEW 1x]"
    (cd /tmp/h4-musl && taskset -c 2 /usr/bin/time -f "  TIME_${mode}_new real=%e user=%U sys=%S rss_kb=%M minflt=%R majflt=%F" \
      perf stat -e cycles,cycles:u,cycles:k,instructions,minor-faults \
      "$BIN4/cc-e2e" $flag "${MUSL_FLAGS[@]}" "${MUSL_SRCS[@]}" 2>&1) | grep -E "TIME_|cycles|instructions|minor-faults|seconds time elapsed"
    echo "  musl1336_$mode total_o_bytes=$(du -sb /tmp/h4-musl | awk '{print $1}') count=$(ls /tmp/h4-musl/*.o | wc -l)"
    echo "  [musl1336 $mode EXISTING 3x]"
    (cd /tmp/h4-musl && taskset -c 2 perf stat -r 3 -e cycles,cycles:u,cycles:k,instructions,minor-faults \
      "$BIN4/cc-e2e" $flag "${MUSL_FLAGS[@]}" "${MUSL_SRCS[@]}" 2>&1) | grep -E "cycles|instructions|minor-faults|seconds time elapsed"
    rm -rf /tmp/h4-musl
  done

  echo "--- Single small-unit per-process fixed cost (20 reps) ---"
  for sf in "$MUSL_ROOT/src/string/strlen.c" "$MUSL_ROOT/src/stdio/vfprintf.c" "$LUA_DIR/lvm.c"; do
    bn=$(basename "$sf")
    if [[ "$sf" == *musl* ]]; then
      uflags=("${MUSL_FLAGS[@]}")
    else
      uflags=("${LUA_FLAGS[@]}")
    fi
    echo "  unit=$bn ($(stat -c%s "$sf") B)"
    for mode in plain dbg; do
      flag=$([ "$mode" = dbg ] && echo "-g" || echo "-g0")
      rm -f /tmp/h4-small.o
      taskset -c 2 perf stat -r 20 -e cycles,instructions,minor-faults \
        "$BIN4/cc-e2e" $flag "${uflags[@]}" "$sf" -o /tmp/h4-small.o 2>&1 | \
        grep -E "cycles|instructions|minor-faults|seconds time elapsed" | sed "s/^/    [$mode] /"
      echo "    [$mode] out_bytes=$(stat -c%s /tmp/h4-small.o)"
      rm -f /tmp/h4-small.o
    done
  done
} | tee "$OUT/h4_small_units.txt"

echo "=== 4. VERIFY ALL 7 COMPACT DWARF5 VARIANTS (incl. line_m1_6 + RADBIN RDI CONTENT) ==="
PATH="$LLVM_BIN:$PATH" python3 "$ROOT/work/scripts/check_compact_dwarf5.py" \
  --buster-ld "$B/build/buster-ld" --radbin "$ROOT/radbin_exe" | tee "$OUT/compat_buster_ld_radbin.txt"
echo "HOLD4A_V2_DONE"
