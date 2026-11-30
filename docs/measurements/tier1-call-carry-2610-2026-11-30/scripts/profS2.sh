#!/bin/bash
# #2610: where the instructions every variant adds go, unthrottled: perf record of instructions:u at a 200003 period for
# the Tier 1 compile of sqlite3.c by main (base), heads, heada and head9, four each in rotating order, one hold.
set -u
D=$HOME/buster-fast-bench/2610-claude2
export EXCLUSIVE_OWNER=claude-2610-carry EXCLUSIVE_TITLE="Tier 1 call saves carried along edges (#2610)" EXCLUSIVE_LINK=https://claude.ai/code/session_01NNmNQtyNX4fDregyKLX19K
X=$HOME/buster-fast-bench/exclusive.sh
OUT=$D/profS2
mkdir -p "$OUT"
cat /proc/sys/kernel/perf_event_max_sample_rate > "$OUT/max_sample_rate.txt"
cat > "$D/profS2-inner.sh" <<'IN2'
#!/bin/bash
D=$HOME/buster-fast-bench/2610-claude2; SQ=/var/lib/buster-9700x/corpora/preprocessor-391e729af658/sqlite; OUT=$D/profS2
for i in 1 2 3 4; do
  case $i in 1) order="base heads heada head9";; 2) order="heads heada head9 base";; 3) order="heada head9 base heads";; 4) order="head9 base heads heada";; esac
  for side in $order; do
    taskset -c 2 perf record -q -e instructions:u -c 200003 -o "$OUT/$side-$i.data" "$D/$side/build/compiler" --tier1 --lanes 1 -c "$SQ/sqlite3.c" -o "/tmp/2610-claude2-prof.o" > /dev/null 2>&1
  done
done
IN2
chmod +x "$D/profS2-inner.sh"
$X timeout 600 "$D/profS2-inner.sh" > "$OUT/record.log" 2>&1
for side in base heads heada head9; do
  for i in 1 2 3 4; do
    perf report -q -n -i "$OUT/$side-$i.data" --sort symbol --percent-limit 0.02 --stdio > "$OUT/$side-$i.symbols.txt" 2>/dev/null
    perf report -q -n -i "$OUT/$side-$i.data" --sort srcline --symbols tier1_emit_cfg_records --percent-limit 0 --stdio > "$OUT/$side-$i.records-lines.txt" 2>/dev/null
  done
done
echo done > "$OUT/status.txt"
