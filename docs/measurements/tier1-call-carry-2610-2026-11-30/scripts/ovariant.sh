#!/bin/bash
# #2610: what the opt-in tree's default path costs: a variant of final-opt's tier1_emit_cfg.c ($1.c) and certificate
# ($2.cert.c), built in final-opt under the lock, then one counted Tier 1 compile of sqlite3.c (exact for a binary)
# against main 3bb011a9's (final-base); the objects compared with main's.
set -u
V=$1; C=$2
D=$HOME/buster-fast-bench/2610-claude2
export EXCLUSIVE_OWNER=claude-2610-carry EXCLUSIVE_TITLE="Tier 1 call saves carried along edges (#2610)" EXCLUSIVE_LINK=https://claude.ai/code/session_01NNmNQtyNX4fDregyKLX19K
X=$HOME/buster-fast-bench/exclusive.sh
SQ=/var/lib/buster-9700x/corpora/preprocessor-391e729af658/sqlite
OUT=$D/ovariants
cp "$OUT/$V.c" "$D/final-opt/src/buster/compiler/tier1_emit_cfg.c"
cp "$OUT/$C.cert.c" "$D/final-opt/src/buster/compiler/tier1_certificate_emitted.c"
$X timeout 1500 bash -c "cd $D/final-opt && ./build.sh --config Release" > "$OUT/$V-$C.build.log" 2>&1 || { echo "$V $C build failed"; exit 1; }
$X taskset -c 2 perf stat -x, -e instructions:u -o "$OUT/$V-$C.csv" "$D/final-opt/build/compiler" --tier1 --lanes 1 -c "$SQ/sqlite3.c" -o /tmp/2610-claude2-ov.o
cmp -s /tmp/2610-claude2-ov.o /tmp/2610-claude2-o-base.o && same="objects as main's" || same="OBJECTS DIFFER from main's"
b=$(awk -F, '/instructions/ {print $1}' "$D/resultsO/compile-base-1.csv"); v=$(awk -F, '/instructions/ {print $1}' "$OUT/$V-$C.csv")
echo "$V with $C certificate: $(( (v - b) / 1000 )) K instructions over main ($same)"
if [ "${3:-}" = on ]; then
  $X taskset -c 2 perf stat -x, -e instructions:u -o "$OUT/$V-$C-on.csv" "$D/final-opt/build/compiler" --tier1 --lanes 1 --tier1-passes=+carry -c "$SQ/sqlite3.c" -o /tmp/2610-claude2-ov-on.o
  cmp -s /tmp/2610-claude2-ov-on.o /tmp/2610-claude2-final-head.o && same="objects as the final round's head" || same="OBJECTS DIFFER from the final round's head"
  v=$(awk -F, '/instructions/ {print $1}' "$OUT/$V-$C-on.csv")
  echo "$V with $C certificate, +carry: $(( (v - b) / 1000 )) K instructions over main ($same)"
fi
