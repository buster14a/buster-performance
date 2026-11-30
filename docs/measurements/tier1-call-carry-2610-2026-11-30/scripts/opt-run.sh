#!/bin/bash
# #2610: the opt-in tree (final-opt: --tier1-passes=+carry, off by default): built under the lock, then the Tier 1 compile
# of sqlite3.c by main 3bb011a9 (final-base), by final-opt as it is and with +carry, six rounds in rotating order on CPU 2;
# the objects compared.
set -u
D=$HOME/buster-fast-bench/2610-claude2
export EXCLUSIVE_OWNER=claude-2610-carry EXCLUSIVE_TITLE="Tier 1 call saves carried along edges (#2610)" EXCLUSIVE_LINK=https://claude.ai/code/session_01NNmNQtyNX4fDregyKLX19K
X=$HOME/buster-fast-bench/exclusive.sh
OUT=$D/resultsO
mkdir -p "$OUT"
$X timeout 1500 bash -c "cd $D/final-opt && ./build.sh --config Release" > "$OUT/build.log" 2>&1
echo "build exit $?" >> "$OUT/status.txt"
cat > "$D/compileO.sh" <<'IN2'
#!/bin/bash
D=$HOME/buster-fast-bench/2610-claude2; SQ=/var/lib/buster-9700x/corpora/preprocessor-391e729af658/sqlite; OUT=$D/resultsO
run() { taskset -c 2 perf stat -x, -e instructions:u,cycles:u -o "$OUT/compile-$1-$2.csv" "$3" --tier1 --lanes 1 $4 -c "$SQ/sqlite3.c" -o "/tmp/2610-claude2-o-$1.o"; }
for i in $(seq 1 6); do
  case $(( i % 3 )) in 0) order="base off on";; 1) order="off on base";; 2) order="on base off";; esac
  for side in $order; do
    case $side in base) run base $i "$D/final-base/build/compiler" "";; off) run off $i "$D/final-opt/build/compiler" "";; on) run on $i "$D/final-opt/build/compiler" "--tier1-passes=+carry";; esac
  done
done
IN2
chmod +x "$D/compileO.sh"
$X timeout 600 "$D/compileO.sh" > "$OUT/compile.log" 2>&1; echo "compile exit $?" >> "$OUT/status.txt"
cmp -s /tmp/2610-claude2-o-base.o /tmp/2610-claude2-o-off.o && echo "default objects identical to main's" >> "$OUT/status.txt" || echo "default objects DIFFER from main's" >> "$OUT/status.txt"
cmp -s /tmp/2610-claude2-o-on.o /tmp/2610-claude2-final-head.o && echo "+carry objects identical to the final round's head" >> "$OUT/status.txt" || echo "+carry objects DIFFER from the final round's head" >> "$OUT/status.txt"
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
    b=statistics.median(val('base',ev))
    print(ev, f'base {b/1e6:,.1f} M;', ' '.join(f'{s} {statistics.median(val(s,ev))/b:.5f} ({(statistics.median(val(s,ev))-b)/1e6:+.2f} M, sd {statistics.stdev(val(s,ev))/1e6:.2f})' for s in ('off','on')), f'base sd {statistics.stdev(val("base",ev))/1e6:.2f}')
PY
echo done >> "$OUT/status.txt"
