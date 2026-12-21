#!/bin/bash
set -euo pipefail
CORPUS=$1; ROUNDS=${2:-5}; N=${3:-10}
W=$HOME/buster-fast-bench/5721-deepseek
IN=$W/inputs
CLANG_RES=$($HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang -print-resource-dir)
RADF=(-c -w -O0 -mcx16 -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 '-DBUILD_GIT_HASH="5b0d5f6"' '-DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103' -nostdinc -I"$IN/raddebugger/src" -I/usr/include/freetype2 -I/usr/include/libpng16 -isystem "$CLANG_RES/include" -isystem /usr/include/x86_64-linux-gnu -isystem /usr/include)
case "$CORPUS" in
  raddbg) ARGS=("${RADF[@]}" "$IN/raddebugger/src/raddbg/raddbg_main.c") ;;
  radbin) ARGS=("${RADF[@]}" "$IN/raddebugger/src/radbin/radbin_main.c") ;;
  lnk) ARGS=("${RADF[@]}" "$IN/raddebugger/src/linker/lnk.c") ;;
  sqlite3) ARGS=(-c -w -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION "$IN/corpus/sqlite/sqlite3.c") ;;
  *) exit 2 ;;
esac
BL=$W/bin/base/buster-wf-cc; HL=$W/bin/head/buster-wf-cc; SP=$W/bin/spawnn
CD=/dev/shm/5721f; rm -rf "$CD"; mkdir -p "$CD" "$W/results/measure"
OUT=$W/results/measure/$CORPUS-fresh.tsv; : > "$OUT"
EV=cycles:u,cycles:k,instructions:u,instructions:k,page-faults
for rd in $(seq 1 "$ROUNDS"); do
  rm -f "$CD"/b* "$CD"/h*
  if [ $((rd % 2)) -eq 1 ]; then
    cp --reflink=never "$BL" "$CD/base-$rd"; cp --reflink=never "$HL" "$CD/head-$rd"
    arms="base head"
  else
    cp --reflink=never "$HL" "$CD/head-$rd"; cp --reflink=never "$BL" "$CD/base-$rd"
    arms="head base"
  fi
  chmod +x "$CD"/base-$rd "$CD"/head-$rd
  for arm in $arms; do
    bin=$CD/$arm-$rd
    # warm the fresh copy's pages (and spawnn/input page cache) once outside counters
    "$bin" "${ARGS[@]}" -o "$CD/out.o"
    csv="$CD/$arm-$rd.csv"
    perf stat -a -C 2 -x, -r 7 -e "$EV" -o "$csv" -- taskset -c 2 "$SP" "$N" "$bin" "${ARGS[@]}" -o "$CD/out.o"
    awk -F, -v c="$CORPUS" -v a="$arm" -v r="$rd" '$0 !~ /^#/ && NF>=3 && $1 ~ /^[0-9.]+$/ {print c"\t"a"\t"r"\t"$3"\t"$1"\t"$4}' "$csv" >> "$OUT"
  done
done
rm -rf "$CD"
python3 - "$OUT" "$CORPUS" <<'PY'
import sys,statistics,collections
rows=[l.split('\t') for l in open(sys.argv[1]) if l.strip() and not l.startswith('#')]
d=collections.defaultdict(list)
for c,a,r,e,v,rsd in rows: d[(e,a)].append(float(v))
for e in ['cycles:u','cycles:k','instructions:u','instructions:k','page-faults']:
 b=d.get((e,'base'),[]); h=d.get((e,'head'),[])
 if b and h:
  bm=statistics.median(b); hm=statistics.median(h)
  print(f"{sys.argv[2]}\t{e}\tbase={bm:.0f}\thead={hm:.0f}\tratio={hm/bm:.5f}\tmins={min(b):.0f},{min(h):.0f}")
PY
