#!/bin/bash
# fuzz-final.sh: both fronts on random texts, the last tree: three seeds at once (a seed's cases saved in its own
# directory, the headers from fuzz/inc), then a sanitized run, then the smoke commands.
S=/scratch
cd $S/fuzz && rm -rf last2 && mkdir -p last2
for seed in 91 92 93; do mkdir -p last2/s$seed; (cd last2/s$seed && ../../frontfuzz --seed $seed --cases 40000 --dir ../../inc --keep-going --verbose > ../run-$seed.log 2>&1) & done; wait
mkdir -p last2/san; (cd last2/san && ASAN_OPTIONS=detect_leaks=0 ../../frontfuzz-san --seed 94 --cases 6000 --dir ../../inc --keep-going > ../run-san.log 2>&1)
cd last2
grep -h "^seed" run-*.log | sort -u
grep -h "^case" run-*.log | sed 's/^case [0-9]*[^:]*: //' | cut -c1-70 | sort | uniq -c | sort -rn | head -20
grep -c "ERROR\|runtime error" run-san.log
echo "== smoke"; $S/t/smoke.sh 2>&1
echo "== done"
