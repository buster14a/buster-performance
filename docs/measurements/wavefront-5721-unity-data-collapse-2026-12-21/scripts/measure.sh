#!/bin/bash
set -euo pipefail
CORPUS=$1; ROUNDS=${2:-3}; N=${3:-10}
W=$HOME/buster-fast-bench/5721-deepseek
IN=$W/inputs
CLANG_RES=$($HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang -print-resource-dir)
RADF=(-c -w -O0 -mcx16 -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 '-DBUILD_GIT_HASH="5b0d5f6"' '-DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103' -nostdinc -I"$IN/raddebugger/src" -I/usr/include/freetype2 -I/usr/include/libpng16 -isystem "$CLANG_RES/include" -isystem /usr/include/x86_64-linux-gnu -isystem /usr/include)
case "$CORPUS" in
  raddbg) ARGS=("${RADF[@]}" "$IN/raddebugger/src/raddbg/raddbg_main.c") ;;
  radbin) ARGS=("${RADF[@]}" "$IN/raddebugger/src/radbin/radbin_main.c") ;;
  lnk) ARGS=("${RADF[@]}" "$IN/raddebugger/src/linker/lnk.c") ;;
  sqlite3) ARGS=(-c -w -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION "$IN/corpus/sqlite/sqlite3.c") ;;
  *) echo "unknown corpus $CORPUS" >&2; exit 2 ;;
esac
BL=$W/bin/base/buster-wf-cc; HL=$W/bin/head/buster-wf-cc; SP=$W/bin/spawnn
CD=/dev/shm/5721/$CORPUS
rm -rf "$CD"; mkdir -p "$CD" "$W/results/measure"
# Object parity first (compile each arm to its own path off the timed path).
"$BL" "${ARGS[@]}" -o "$CD/base.o"
"$HL" "${ARGS[@]}" -o "$CD/head.o"
cmp "$CD/base.o" "$CD/head.o"
sha256sum "$CD/base.o" "$CD/head.o" > "$W/results/measure/$CORPUS-sha256.txt"
echo "parity $CORPUS OK $(stat -c%s "$CD/head.o") bytes"
# Warm the compiler, output path and page cache.
"$BL" "${ARGS[@]}" -o "$CD/out.o"
"$HL" "${ARGS[@]}" -o "$CD/out.o"
EV=cycles:u,cycles:k,instructions:u,instructions:k,page-faults,minor-faults
OUT=$W/results/measure/$CORPUS.tsv
: > "$OUT"
{
  echo "# corpus=$CORPUS rounds=$ROUNDS spawnn=$N"
  echo "# date=$(date -u +%FT%TZ)"
  echo "# THP=$(cat /sys/kernel/mm/transparent_hugepage/enabled)"
  echo "# BUDDY=$(tr '\n' '|' < /proc/buddyinfo)"
} > "$OUT.header"
for rd in $(seq 1 "$ROUNDS"); do
  if [ $((rd % 2)) -eq 1 ]; then arms="base head"; else arms="head base"; fi
  for arm in $arms; do
    bin=$BL; [ "$arm" = head ] && bin=$HL
    csv="$CD/$arm-r$rd.csv"
    if ! perf stat -a -C 2 -x, -r 7 -e "$EV" -o "$csv" -- taskset -c 2 "$SP" "$N" "$bin" "${ARGS[@]}" -o "$CD/out.o"; then
      echo "perf stat failed $CORPUS $arm round $rd" >&2
      exit 1
    fi
    awk -F, -v c="$CORPUS" -v a="$arm" -v r="$rd" '$0 !~ /^#/ && NF>=3 && $1 ~ /^[0-9.]+$/ {print c"\t"a"\t"r"\t"$3"\t"$1"\t"$4}' "$csv" >> "$OUT"
  done
done
cat "$OUT.header" > "$OUT.full"
cat "$OUT" >> "$OUT.full"
rm -rf "$CD"
python3 - "$OUT" "$CORPUS" <<'PY'
import sys, statistics, collections
path, corpus = sys.argv[1], sys.argv[2]
rows=[l.split('\t') for l in open(path) if l.strip() and not l.startswith('#')]
data=collections.defaultdict(list)
for c,a,r,ev,val,rsd in rows:
    data[(ev,a)].append(float(val))
for ev in ['cycles:u','cycles:k','instructions:u','instructions:k','page-faults','minor-faults']:
    b=data.get((ev,'base'),[]); h=data.get((ev,'head'),[])
    if not b or not h: continue
    bm=statistics.median(b); hm=statistics.median(h)
    print(f"{corpus}\t{ev}\tbase={bm:.0f}\thead={hm:.0f}\tratio={hm/bm if bm else 0:.5f}\tbase_vals={','.join(str(int(x)) for x in b)}\thead_vals={','.join(str(int(x)) for x in h)}")
# total cycles per compile is also in rows; spawnn runs N, perf -r 7 repeats? verify raw values
PY
