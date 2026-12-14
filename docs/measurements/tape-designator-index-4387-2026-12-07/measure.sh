#!/bin/sh
# Timing sweep for #4387: Release baseline (ed4b2de1c) and fix, designated and positional rows of 25/100/400/1600
# members, 160,000 entries each, five perf repetitions per point, pinned to CPU 2. One lock hold for the whole sweep.
cd ~/buster-fast-bench/4387-claude || exit 1
mkdir -p out
printf 'build\tmembers\tform\trep\tcycles_u\tentries\n' > measure.tsv
for b in base fix; do
  for m in 25 100 400 1600; do
    for f in desig pos; do
      for r in 1 2 3 4 5; do
        perf stat -x, -o perf.tmp -e cycles:u timeout -k 5 120 taskset -c 2 ./$b/build/compiler -c -w rows/$f-$m.c -o out/$b-$f-$m.o > /dev/null 2>&1
        status=$?
        cycles=$(grep cycles perf.tmp | cut -d, -f1)
        printf '%s\t%s\t%s\t%s\t%s\t%s\n' "$b" "$m" "$f" "$r" "${cycles:-NA}" 160000 >> measure.tsv
        echo "exit=$status $b $f $m rep $r cycles=${cycles:-NA}"
      done
    done
  done
done
echo sweep-done
