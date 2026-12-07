#!/bin/sh
# One lock hold: user cycles of each unit, base and fix Release compilers, 3 repeats; objects compared.
R="$HOME/buster-fast-bench/4381-claude-repro"
OUT="$HOME/buster-fast-bench/4381-claude-results"
mkdir -p "$OUT"
cd "$R" || exit 1
for tree in base fix; do
  C="$HOME/buster-fast-bench/4381-claude-$tree/build/compiler"
  for u in once1000 guard1000 once4000 guard4000 once16000 guard16000 few; do
    for rep in 1 2 3; do
      perf stat -x, -e cycles:u -o "$OUT/$tree-$u-$rep.perf" -- "$C" -c -w "$u/unit.c" -o "$OUT/$tree-$u.o" || echo "FAIL $tree $u $rep"
    done
  done
  for rep in 1 2 3; do
    perf stat -x, -e cycles:u -o "$OUT/$tree-notape-once16000-$rep.perf" -- "$C" --no-tape -c -w once16000/unit.c -o "$OUT/$tree-notape-once16000.o" || echo "FAIL $tree notape $rep"
  done
done
for u in once1000 guard1000 once4000 guard4000 once16000 guard16000 few; do
  cmp -s "$OUT/base-$u.o" "$OUT/fix-$u.o" && echo "same object $u" || echo "DIFFERENT object $u"
done
cmp -s "$OUT/base-notape-once16000.o" "$OUT/fix-notape-once16000.o" && echo "same object notape" || echo "DIFFERENT object notape"
for f in "$OUT"/*.perf; do
  echo "$(basename "$f" .perf) $(grep cycles "$f" | cut -d, -f1)"
done
echo MEASURE_DONE
