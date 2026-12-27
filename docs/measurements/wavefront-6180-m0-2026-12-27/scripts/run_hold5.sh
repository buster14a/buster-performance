#!/usr/bin/env bash
set -euo pipefail
ROOT="$HOME/buster-fast-bench/6180-agy"
B="$ROOT/buster"
WFB="$B/build/wf_bench"
CLANG="$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang"
HOST_FLAGS=$(cd "$B" && BUSTER_HOST_ARCH=znver5 ./build.sh print-host-flags | tr "\0" " ")
CC_COMPILE=$(awk '$1=="buster-cc" && $2=="compile" {for(i=3;i<=NF;i++) if($i!="-Werror") printf "%s ", $i}' "$B/src/buster/app/drivers.flags")
CC_LINK=$(awk '$1=="buster-cc" && $2=="link" {for(i=3;i<=NF;i++) printf "%s ", $i}' "$B/src/buster/app/drivers.flags")
BIN4="$ROOT/work/hold4_bins"
OUT="$ROOT/results"
SQ="$ROOT/wavefront-inputs/corpus/sqlite/sqlite3.c"
mkdir -p "$BIN4" "$OUT"

build_e2e() {
  local name="$1" scale="$2"
  local D="$ROOT/work/h5src_$name"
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

echo "=== 1. BUILD HOLD 5 TWO-COPY BINARIES (branch-free encode/entries + pos sanitize) ==="
build_e2e cc-e2e      0 &
build_e2e cc-e2e-161k 1 &
build_e2e cc-e2e-fold 2 &
wait
sync && sleep 1
echo "=== PRE-CHECK loadavg & ps ==="
cat /proc/loadavg
ps -eo pid,comm,pcpu,psr --sort=-pcpu | awk 'NR<=6'

run_pair() {
  local tag="$1" state="$2" b1="$3" f1="$4" l2="$5" b2="$6" f2="$7"
  rm -rf /tmp/h5p && mkdir -p /tmp/h5p
  echo "=== PAIR: $tag ($state, 8 copies x 15 reps) ==="
  "$WFB" --pair --cpu 2 --copies 8 --reps 15 --copy-dir /tmp/h5p --out-state "$state" --core-cycles -- \
    plain "$b1" $f1 -w -c "$SQ" -o /tmp/h5p/out0.o ::: \
    "$l2" "$b2" $f2 -w -c "$SQ" -o /tmp/h5p/out1.o > "$OUT/h5_${tag}.txt"
  grep -E "^(copies|copies-cycles|control|  plain|  ${l2})" "$OUT/h5_${tag}.txt" | tail -n 12
  rm -rf /tmp/h5p
}

run_pair live_existing existing "$BIN4/cc-e2e" "" dbg-live "$BIN4/cc-e2e"      "-g"
run_pair 161k_existing existing "$BIN4/cc-e2e" "" dbg-161k "$BIN4/cc-e2e-161k" "-g"
run_pair fold_existing existing "$BIN4/cc-e2e" "" dbg-fold "$BIN4/cc-e2e-fold" "-g"
run_pair live_new      new      "$BIN4/cc-e2e" "" dbg-live "$BIN4/cc-e2e"      "-g"
run_pair 161k_new      new      "$BIN4/cc-e2e" "" dbg-161k "$BIN4/cc-e2e-161k" "-g"
run_pair fold_new      new      "$BIN4/cc-e2e" "" dbg-fold "$BIN4/cc-e2e-fold" "-g"

echo "=== HOLD 5 UN-MULTIPLEXED ZEN 5 HARDWARE COUNTERS (CPU 2, perf stat -r 10, existing) ==="
{
  "$BIN4/cc-e2e" -w -c "$SQ" -o /tmp/h5-p0.o
  "$BIN4/cc-e2e" -g -w -c "$SQ" -o /tmp/h5-p1.o
  "$BIN4/cc-e2e-161k" -g -w -c "$SQ" -o /tmp/h5-p2.o
  "$BIN4/cc-e2e-fold" -g -w -c "$SQ" -o /tmp/h5-p3.o
  echo "  sizes: plain=$(stat -c%s /tmp/h5-p0.o) live=$(stat -c%s /tmp/h5-p1.o) 161k=$(stat -c%s /tmp/h5-p2.o) fold=$(stat -c%s /tmp/h5-p3.o)"
  for entry in \
    "plain|$BIN4/cc-e2e||/tmp/h5-p0.o" \
    "dbg-live|$BIN4/cc-e2e|-g|/tmp/h5-p1.o" \
    "dbg-161k|$BIN4/cc-e2e-161k|-g|/tmp/h5-p2.o" \
    "dbg-fold|$BIN4/cc-e2e-fold|-g|/tmp/h5-p3.o"; do
    IFS='|' read -r nm bin flg outo <<< "$entry"
    echo "--- EXISTING: $nm (group1: core/insns/bmiss) ---"
    taskset -c 2 perf stat -r 10 -e cycles,cycles:u,cycles:k,instructions,branch-misses \
      "$bin" $flg -w -c "$SQ" -o "$outo" 2>&1 | grep -E "cycles|instructions|branch-misses|seconds time elapsed"
    echo "--- EXISTING: $nm (group2: L1I/L1D/dTLB/faults) ---"
    taskset -c 2 perf stat -r 10 -e L1-icache-load-misses,L1-dcache-load-misses,dTLB-load-misses,minor-faults \
      "$bin" $flg -w -c "$SQ" -o "$outo" 2>&1 | grep -E "icache|dcache|dTLB|minor-faults|seconds time elapsed"
  done
  echo "--- HOLD 5 PROFILE dbg-live (cycles:u, 10x) ---"
  taskset -c 2 perf record -e cycles:u -F 9999 -o /tmp/h5.perf -- bash -c "for i in 1 2 3 4 5 6 7 8 9 10; do '$BIN4/cc-e2e' -g -w -c '$SQ' -o /tmp/h5-p1.o; done" 2>/dev/null
  perf report -i /tmp/h5.perf --stdio --no-children --percent-limit 0.5 2>/dev/null | grep -E "^[[:space:]]*[0-9]+\.[0-9]+%" | head -n 22
  rm -f /tmp/h5.perf /tmp/h5-p0.o /tmp/h5-p1.o /tmp/h5-p2.o /tmp/h5-p3.o
} | tee "$OUT/h5_e2e_perf.txt"

echo "=== POST-CHECK loadavg & ps ==="
cat /proc/loadavg
ps -eo pid,comm,pcpu,psr --sort=-pcpu | awk 'NR<=6'
echo "HOLD5_DONE"
