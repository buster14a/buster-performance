#!/bin/bash
# #2610's final round on the 9700X: Release builds of main 3bb011a9 (final-base) and the branch (final-head); the Tier 1
# compile of sqlite3.c by each, 12 pairs in alternating order; speedtest1 and Lua 5.4.8 built by each at baseline x86-64,
# run at eight text paddings, five rounds each, alternating; the verification hash and the scripts' outputs; and Lua's
# objects by head9 and by head9's tree with the final emitter (bin/vsweep), compared. One lock hold per step.
set -u
D=$HOME/buster-fast-bench/2610-claude2
cd "$D"
export EXCLUSIVE_OWNER=claude-2610-carry EXCLUSIVE_TITLE="Tier 1 call saves carried along edges (#2610)" EXCLUSIVE_LINK=https://claude.ai/code/session_01NNmNQtyNX4fDregyKLX19K
X=$HOME/buster-fast-bench/exclusive.sh
OUT=$D/resultsF
mkdir -p "$OUT"
for side in base head; do
  $X timeout 1500 bash -c "cd $D/final-$side && ./build.sh --config Release" > "$OUT/build-$side.log" 2>&1
  echo "build $side exit $?" >> "$OUT/status.txt"
done
cat > "$D/compileF.sh" <<'IN2'
#!/bin/bash
D=$HOME/buster-fast-bench/2610-claude2; SQ=/var/lib/buster-9700x/corpora/preprocessor-391e729af658/sqlite; OUT=$D/resultsF
for i in $(seq 1 12); do
  if (( i % 2 )); then order="base head"; else order="head base"; fi
  for side in $order; do
    taskset -c 2 perf stat -x, -e instructions:u,cycles:u -o "$OUT/compile-$side-$i.csv" "$D/final-$side/build/compiler" --tier1 --lanes 1 -c "$SQ/sqlite3.c" -o "/tmp/2610-claude2-final-$side.o"
  done
done
IN2
chmod +x "$D/compileF.sh"
$X timeout 900 "$D/compileF.sh" > "$OUT/compile.log" 2>&1; echo "compile exit $?" >> "$OUT/status.txt"
cat > "$D/programsF.sh" <<'IN2'
#!/bin/bash
set -e
D=$HOME/buster-fast-bench/2610-claude2; SQ=/var/lib/buster-9700x/corpora/preprocessor-391e729af658/sqlite; IN=$D/inputs
build() {
  local compiler=$1 P=$2
  mkdir -p "$P/lua"
  common=(--tier1 --lanes 1 -fno-asynchronous-unwind-tables -march=x86-64 -c)
  "$compiler" "${common[@]}" -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I"$SQ" -I"$IN" "$IN/speedtest1-unity.c" -o "$P/speedtest1.o"
  for name in lapi lcode lctype ldebug ldo ldump lfunc lgc llex lmem lobject lopcodes lparser lstate lstring ltable ltm lundump lvm lzio lauxlib lbaselib lcorolib ldblib liolib lmathlib loadlib loslib lstrlib ltablib lutf8lib linit lua; do
    "$compiler" "${common[@]}" -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX '-Dluai_makeseed(L)=0x2768u' "$IN/lua-5.4.8/src/$name.c" -o "$P/lua/$name.o"
  done
}
for side in base head; do
  P=$D/programsF/$side
  build "$D/final-$side/build/compiler" "$P"
  for pad in 0 16 32 48 64 80 96 112; do
    printf '.text\n.globl pad_2610\npad_2610:\n.skip %d, 0x90\n' "$pad" | as -o "$D/programsF/pad-$pad.o"
    clang -no-pie "$D/programsF/pad-$pad.o" "$P/speedtest1.o" -lm -ldl -o "$P/speedtest1-$pad"
    clang -no-pie "$D/programsF/pad-$pad.o" "$P"/lua/*.o -lm -ldl -o "$P/lua-$pad"
  done
done
build "$D/head9/build/compiler" "$D/programsF/old-head9"
build "$D/bin/vsweep" "$D/programsF/old-vsweep"
IN2
chmod +x "$D/programsF.sh"
$X timeout 900 "$D/programsF.sh" > "$OUT/programs.log" 2>&1; echo "programs exit $?" >> "$OUT/status.txt"
diff <(cd "$D/programsF/old-head9" && sha256sum speedtest1.o lua/*.o) <(cd "$D/programsF/old-vsweep" && sha256sum speedtest1.o lua/*.o) > /dev/null && echo "vsweep's speedtest1 and Lua objects identical to head9's" >> "$OUT/status.txt" || echo "vsweep's objects DIFFER from head9's" >> "$OUT/status.txt"
cat > "$D/runsF.sh" <<'IN2'
#!/bin/bash
D=$HOME/buster-fast-bench/2610-claude2; IN=$D/inputs; OUT=$D/resultsF; pad=$1
st=(--shrink-memory --reprepare --stats --journal wal --size 5 --heap 40000000 64 --testset mix1)
for round in 1 2 3 4 5; do
  if (( round % 2 )); then order="base head"; else order="head base"; fi
  for side in $order; do
    P=$D/programsF/$side
    rm -rf /tmp/2610-claude2-db; mkdir -p /tmp/2610-claude2-db
    taskset -c 2 perf stat -x, -e instructions:u,cycles:u -o "$OUT/run-$side-$pad-$round-speedtest1.csv" "$P/speedtest1-$pad" "${st[@]}" /tmp/2610-claude2-db/t.db > /dev/null 2>&1
    for w in tables arithmetic calls strings closures; do
      taskset -c 2 perf stat -x, -e instructions:u,cycles:u -o "$OUT/run-$side-$pad-$round-$w.csv" "$P/lua-$pad" "$IN/scripts/$w.lua" > "$OUT/out-$side-$w.txt" 2>&1
    done
  done
done
rm -rf /tmp/2610-claude2-db
IN2
chmod +x "$D/runsF.sh"
for pad in 0 16 32 48 64 80 96 112; do
  $X timeout 600 "$D/runsF.sh" $pad >> "$OUT/runs.log" 2>&1; echo "runs $pad exit $?" >> "$OUT/status.txt"
done
for w in tables arithmetic calls strings closures; do cmp -s "$OUT/out-base-$w.txt" "$OUT/out-head-$w.txt" || echo "output of $w differs" >> "$OUT/status.txt"; done
for side in base head; do
  rm -rf /tmp/2610-claude2-v; mkdir -p /tmp/2610-claude2-v
  $X timeout 300 "$D/programsF/$side/speedtest1-0" --shrink-memory --reprepare --stats --journal wal --size 5 --heap 40000000 64 --testset mix1 --verify /tmp/2610-claude2-v/v.db 2>&1 | grep 'Verification Hash' > "$OUT/verify-$side.txt"
done
rm -rf /tmp/2610-claude2-v
cmp -s "$OUT/verify-base.txt" "$OUT/verify-head.txt" && echo "verification hashes equal: $(cat $OUT/verify-head.txt)" >> "$OUT/status.txt" || echo "verification hashes DIFFER" >> "$OUT/status.txt"
echo done >> "$OUT/status.txt"
