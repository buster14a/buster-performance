#!/bin/bash
# #2610: one variant of tier1_emit_cfg.c ($1, ~/buster-fast-bench/2610-claude2/variants/$1.c), built in heada's tree under
# the lock, then one counted Tier 1 compile of sqlite3.c (user instructions are exact for a binary), against main's.
set -u
V=$1
D=$HOME/buster-fast-bench/2610-claude2
export EXCLUSIVE_OWNER=claude-2610-carry EXCLUSIVE_TITLE="Tier 1 call saves carried along edges (#2610)" EXCLUSIVE_LINK=https://claude.ai/code/session_01NNmNQtyNX4fDregyKLX19K
X=$HOME/buster-fast-bench/exclusive.sh
SQ=/var/lib/buster-9700x/corpora/preprocessor-391e729af658/sqlite
OUT=$D/variants
mkdir -p "$OUT" "$D/bin"
cp "$OUT/$V.c" "$D/heada/src/buster/compiler/tier1_emit_cfg.c"
[ -f "$OUT/original.cert.c" ] || cp "$D/heada/src/buster/compiler/tier1_certificate_emitted.c" "$OUT/original.cert.c"
if [ -f "$OUT/$V.cert.c" ]; then cp "$OUT/$V.cert.c" "$D/heada/src/buster/compiler/tier1_certificate_emitted.c"; else cp "$OUT/original.cert.c" "$D/heada/src/buster/compiler/tier1_certificate_emitted.c"; fi
$X timeout 1500 bash -c "cd $D/heada && ./build.sh --config Release" > "$OUT/$V.build.log" 2>&1 || { echo "$V build failed"; tail -5 "$OUT/$V.build.log"; exit 1; }
cp "$D/heada/build/compiler" "$D/bin/$V"
[ -f "$OUT/base.instructions" ] || $X taskset -c 2 perf stat -x, -e instructions:u -o "$OUT/base.csv" "$D/base/build/compiler" --tier1 --lanes 1 -c "$SQ/sqlite3.c" -o /tmp/2610-claude2-vbase.o
[ -f "$OUT/base.instructions" ] || awk -F, '/instructions/ {print $1}' "$OUT/base.csv" > "$OUT/base.instructions"
$X taskset -c 2 perf stat -x, -e instructions:u -o "$OUT/$V.csv" "$D/bin/$V" --tier1 --lanes 1 -c "$SQ/sqlite3.c" -o /tmp/2610-claude2-v.o
cmp -s /tmp/2610-claude2-v.o /tmp/2610-claude2-head9.o && same="objects as head9" || same="OBJECTS DIFFER from head9"
b=$(cat "$OUT/base.instructions"); v=$(awk -F, '/instructions/ {print $1}' "$OUT/$V.csv")
size=$(nm -S "$D/bin/$V" | awk '$4=="tier1_emit_cfg_records" {print strtonum("0x"$2)}' | head -1)
echo "$V: $(( (v - b) / 1000 )) K instructions over main ($same; records $size bytes)"
