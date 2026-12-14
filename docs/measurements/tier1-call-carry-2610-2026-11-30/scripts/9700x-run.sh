#!/bin/bash
# #2610 on the 9700X: Release builds of main df6b139e (base) and the carried rows and loads (head, af7726fa), the Tier 1 compile of
# sqlite3.c by each, then speedtest1 and Lua 5.4.8 built by each and run at four text paddings. One lock hold per step.
set -u
D=$HOME/buster-fast-bench/2610-claude2
cd "$D"
export EXCLUSIVE_OWNER=claude-2610-carry EXCLUSIVE_TITLE="Tier 1 call saves carried along edges (#2610)" EXCLUSIVE_LINK=https://claude.ai/code/session_01NNmNQtyNX4fDregyKLX19K
X=$HOME/buster-fast-bench/exclusive.sh
SQ=/var/lib/buster-9700x/corpora/preprocessor-391e729af658/sqlite
IN=$D/inputs
OUT=$D/results
mkdir -p "$OUT"
load() { echo "== $1 $(date -u +%FT%TZ) $(cat /proc/loadavg)"; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -6; }
for side in base head; do
  $X timeout 1500 bash -c "cd $D/$side && ./build.sh --config Release" > "$OUT/build-$side.log" 2>&1
  echo "build $side exit $?" >> "$OUT/status.txt"
done
cmp -s base/build/compiler head/build/compiler && echo "compilers identical?!" >> "$OUT/status.txt"
# The Tier 1 compile of sqlite3.c, pairs in alternating order.
cat > "$D/compile.sh" <<'IN2'
#!/bin/bash
D=$HOME/buster-fast-bench/2610-claude2; SQ=/var/lib/buster-9700x/corpora/preprocessor-391e729af658/sqlite; OUT=$D/results
for i in $(seq 1 12); do
  if (( i % 2 )); then order="base head"; else order="head base"; fi
  for side in $order; do
    taskset -c 2 perf stat -x, -e instructions:u,cycles:u -o "$OUT/compile-$side-$i.csv" "$D/$side/build/compiler" --tier1 --lanes 1 -c "$SQ/sqlite3.c" -o "/tmp/2610-claude2-$side.o"
  done
done
IN2
chmod +x "$D/compile.sh"
{ load before; $X timeout 600 "$D/compile.sh"; echo "compile exit $?"; load after; } > "$OUT/compile.log" 2>&1
cmp "/tmp/2610-claude2-base.o" "/tmp/2610-claude2-head.o" > /dev/null && echo "objects identical?!" >> "$OUT/status.txt"
# The programs, by each compiler, at baseline x86-64, as the callgrind counts were.
cat > "$D/programs.sh" <<'IN2'
#!/bin/bash
set -e
D=$HOME/buster-fast-bench/2610-claude2; SQ=/var/lib/buster-9700x/corpora/preprocessor-391e729af658/sqlite; IN=$D/inputs
printf '#include "sqlite3.c"\n#define randomFunc speedtest1_randomFunc\n#include "speedtest1.c"\n' > "$IN/speedtest1-unity.c"
for side in base head; do
  P=$D/programs/$side; mkdir -p "$P/lua"
  common=(--tier1 --lanes 1 -fno-asynchronous-unwind-tables -march=x86-64 -c)
  "$D/$side/build/compiler" "${common[@]}" -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I"$SQ" -I"$IN" "$IN/speedtest1-unity.c" -o "$P/speedtest1.o"
  for name in lapi lcode lctype ldebug ldo ldump lfunc lgc llex lmem lobject lopcodes lparser lstate lstring ltable ltm lundump lvm lzio lauxlib lbaselib lcorolib ldblib liolib lmathlib loadlib loslib lstrlib ltablib lutf8lib linit lua; do
    "$D/$side/build/compiler" "${common[@]}" -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX '-Dluai_makeseed(L)=0x2768u' "$IN/lua-5.4.8/src/$name.c" -o "$P/lua/$name.o"
  done
  for pad in 0 16 32 48; do
    printf '.text\n.globl pad_2610\npad_2610:\n.skip %d, 0x90\n' "$pad" | as -o "$D/programs/pad-$pad.o"
    clang -no-pie "$D/programs/pad-$pad.o" "$P/speedtest1.o" -lm -ldl -o "$P/speedtest1-$pad"
    clang -no-pie "$D/programs/pad-$pad.o" "$P"/lua/*.o -lm -ldl -o "$P/lua-$pad"
  done
done
IN2
chmod +x "$D/programs.sh"
$X timeout 600 "$D/programs.sh" > "$OUT/programs.log" 2>&1; echo "programs exit $?" >> "$OUT/status.txt"
# The runs: per padding one hold, five rounds of each side's speedtest1 and five Lua scripts, alternating order.
cat > "$D/runs.sh" <<'IN2'
#!/bin/bash
D=$HOME/buster-fast-bench/2610-claude2; IN=$D/inputs; OUT=$D/results; pad=$1
st=(--shrink-memory --reprepare --stats --journal wal --size 5 --heap 40000000 64 --testset mix1)
for round in 1 2 3 4 5; do
  if (( round % 2 )); then order="base head"; else order="head base"; fi
  for side in $order; do
    P=$D/programs/$side
    rm -rf /tmp/2610-claude2-db; mkdir -p /tmp/2610-claude2-db
    taskset -c 2 perf stat -x, -e instructions:u,cycles:u -o "$OUT/run-$side-$pad-$round-speedtest1.csv" "$P/speedtest1-$pad" "${st[@]}" /tmp/2610-claude2-db/t.db > /dev/null 2>&1
    for w in tables arithmetic calls strings closures; do
      taskset -c 2 perf stat -x, -e instructions:u,cycles:u -o "$OUT/run-$side-$pad-$round-$w.csv" "$P/lua-$pad" "$IN/scripts/$w.lua" > "$OUT/out-$side-$w.txt" 2>&1
    done
  done
done
rm -rf /tmp/2610-claude2-db
IN2
chmod +x "$D/runs.sh"
for pad in 0 16 32 48; do
  { load "pad $pad"; $X timeout 600 "$D/runs.sh" $pad; echo "runs $pad exit $?"; load after; } >> "$OUT/runs.log" 2>&1
done
# The verification hash, once a side, outside the timed runs.
for side in base head; do
  rm -rf /tmp/2610-claude2-v; mkdir -p /tmp/2610-claude2-v
  $X timeout 300 "$D/programs/$side/speedtest1-0" --shrink-memory --reprepare --stats --journal wal --size 5 --heap 40000000 64 --testset mix1 --verify /tmp/2610-claude2-v/v.db 2>&1 | grep 'Verification Hash' > "$OUT/verify-$side.txt"
done
rm -rf /tmp/2610-claude2-v
echo done >> "$OUT/status.txt"
