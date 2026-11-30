#!/bin/bash
# #2610 round 5: headw (each carried load woken alone, the carried rows compared as vectors) built in heada's tree, then
# 12 rounds of the Tier 1 compile of sqlite3.c by main (base), head9 and headw in rotating order on CPU 2, the objects
# compared, and four instructions:u profiles of headw.
set -u
D=$HOME/buster-fast-bench/2610-claude2
export EXCLUSIVE_OWNER=claude-2610-carry EXCLUSIVE_TITLE="Tier 1 call saves carried along edges (#2610)" EXCLUSIVE_LINK=https://claude.ai/code/session_01NNmNQtyNX4fDregyKLX19K
X=$HOME/buster-fast-bench/exclusive.sh
OUT=$D/resultsW
mkdir -p "$OUT" "$D/bin"
cp "$D/headw.c" "$D/heada/src/buster/compiler/tier1_emit_cfg.c"
$X timeout 1500 bash -c "cd $D/heada && ./build.sh --config Release" > "$OUT/build.log" 2>&1
echo "build exit $?" >> "$OUT/status.txt"
cp "$D/heada/build/compiler" "$D/bin/headw"
cat > "$D/compileW.sh" <<'IN2'
#!/bin/bash
D=$HOME/buster-fast-bench/2610-claude2; SQ=/var/lib/buster-9700x/corpora/preprocessor-391e729af658/sqlite; OUT=$D/resultsW
declare -A BIN=([base]=$D/base/build/compiler [head9]=$D/head9/build/compiler [headw]=$D/bin/headw)
for i in $(seq 1 12); do
  case $(( i % 3 )) in 0) order="base head9 headw";; 1) order="head9 headw base";; 2) order="headw base head9";; esac
  for side in $order; do
    taskset -c 2 perf stat -x, -e instructions:u,cycles:u -o "$OUT/compile-$side-$i.csv" "${BIN[$side]}" --tier1 --lanes 1 -c "$SQ/sqlite3.c" -o "/tmp/2610-claude2-$side.o"
  done
done
for i in 1 2 3 4; do
  taskset -c 2 perf record -q -e instructions:u -c 200003 -o "$OUT/headw-$i.data" "$D/bin/headw" --tier1 --lanes 1 -c "$SQ/sqlite3.c" -o "/tmp/2610-claude2-prof.o" > /dev/null 2>&1
done
IN2
chmod +x "$D/compileW.sh"
$X timeout 900 "$D/compileW.sh" > "$OUT/compile.log" 2>&1; echo "compile exit $?" >> "$OUT/status.txt"
cmp /tmp/2610-claude2-head9.o /tmp/2610-claude2-headw.o > /dev/null && echo "headw objects identical to head9" >> "$OUT/status.txt"
for i in 1 2 3 4; do
  perf report -q -n -i "$OUT/headw-$i.data" --sort symbol --percent-limit 0.02 --stdio > "$OUT/headw-$i.symbols.txt" 2>/dev/null
done
python3 - "$OUT" <<'PY' >> "$OUT/status.txt"
import sys,glob,statistics
out=sys.argv[1]
def val(side,ev):
    r=[]
    for f in glob.glob(f'{out}/compile-{side}-*.csv'):
        for line in open(f):
            p=line.split(',')
            if len(p)>3 and p[2].startswith(ev): r.append(float(p[0]))
    return r
for ev in ('instructions:u','cycles:u'):
    b=statistics.mean(val('base',ev))
    print(ev,' '.join(f'{s} {statistics.mean(val(s,ev))/b:.5f} ({(statistics.mean(val(s,ev))-b)/1e6:+.1f} M, sd {statistics.stdev(val(s,ev))/1e6:.1f})' for s in ('head9','headw')), f'base sd {statistics.stdev(val("base",ev))/1e6:.1f}')
PY
echo done >> "$OUT/status.txt"
