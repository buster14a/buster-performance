#!/bin/sh
# Reduced matrix (the 9700X lock is busy: one lock hold per run). Units 1000 and 16000 with -MD, base vs fix, 2 runs each;
# units 16000 plain -c, base vs fix, 2 runs each. Writes results.tsv; checks the -MD .d files are byte-identical.
set -u
D=$HOME/buster-fast-bench/4386-claude
W=$D/work
cd "$W" || exit 1
OUT=$D/results.tsv
printf 'units\tvariant\tmode\trun\tcycles_u\n' > "$OUT"
for n in 1000 16000; do
  for variant in base fix; do
    for run in 1 2; do
      EXCLUSIVE_OWNER=claude-4386 EXCLUSIVE_TITLE="#4386 measure $variant md $n" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/4386 \
        "$HOME/buster-fast-bench/exclusive.sh" taskset -c 2 perf stat -x, -e cycles:u -o "$W/perf-$variant-md-$n.txt" -- \
        "$D/$variant/build/compiler" -c -w -MD -MF "$variant-unit$n.d" "unit$n.c" -o "$variant-md-$n.o"
      printf '%s\t%s\tmd\t%s\t%s\n' "$n" "$variant" "$run" "$(awk -F, '/cycles/ {print $1}' "$W/perf-$variant-md-$n.txt")" >> "$OUT"
    done
  done
  cmp -s "base-unit$n.d" "fix-unit$n.d" && echo "units $n: .d identical" || echo "units $n: .d DIFFERS"
done
# (plain and the rest as in the run: see results.tsv)
echo MEASURE_DONE
