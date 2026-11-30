#!/bin/bash
# #2610, the compile's cost again: main c1a22346 (base2) against the branch with the worklist solver (head3), each
# a Release build, then 12 alternating pairs of the Tier 1 compile of sqlite3.c on CPU 2. One lock hold per step.
set -u
D=$HOME/buster-fast-bench/2610-claude
cd "$D"
export EXCLUSIVE_OWNER=claude-2610 EXCLUSIVE_TITLE="Tier 1 call-save rows across joins and loops (#2610)" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/2610
X=$HOME/buster-fast-bench/exclusive.sh
OUT=$D/results2
mkdir -p "$OUT"
load() { echo "== $1 $(date -u +%FT%TZ) $(cat /proc/loadavg)"; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -6; }
for side in base2 head3; do
  $X timeout 1500 bash -c "cd $D/$side && ./build.sh --config Release" > "$OUT/build-$side.log" 2>&1
  echo "build $side exit $?" >> "$OUT/status.txt"
done
cat > "$D/compile2.sh" <<'IN2'
#!/bin/bash
D=$HOME/buster-fast-bench/2610-claude; SQ=/var/lib/buster-9700x/corpora/preprocessor-391e729af658/sqlite; OUT=$D/results2
for i in $(seq 1 12); do
  if (( i % 2 )); then order="base2 head3"; else order="head3 base2"; fi
  for side in $order; do
    taskset -c 2 perf stat -x, -e instructions:u,cycles:u -o "$OUT/compile-$side-$i.csv" "$D/$side/build/compiler" --tier1 --lanes 1 -c "$SQ/sqlite3.c" -o "/tmp/2610-claude-$side.o"
  done
done
IN2
chmod +x "$D/compile2.sh"
{ load before; $X timeout 600 "$D/compile2.sh"; echo "compile exit $?"; load after; } > "$OUT/compile.log" 2>&1
echo done >> "$OUT/status.txt"
