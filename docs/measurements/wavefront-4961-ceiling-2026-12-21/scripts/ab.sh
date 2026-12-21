#!/usr/bin/env bash
# benchpress side: ab.sh BASE TREE CORPUS...: stage counters of two trees, two interleaved rounds.
D="$HOME/buster-fast-bench/4961-ceiling-claude"; cd "$D"; B="$1"; N="$2"; shift 2
if [ -z "${NOBUILD:-}" ]; then mkdir -p "out/$N"; timeout 400 scripts/build.sh "$D/$N" "$D/bin-$N" > "out/$N.build.txt" 2>&1 || { echo "build failed"; grep -E "error" "out/$N.build.txt" | head; exit 1; }; fi
mkdir -p "out/$N"
for c in "$@"; do
  for r in 1 2; do for b in $B $N; do scripts/stages.sh "$D/bin-$b/buster-wf" $c "$D/out/$N/ab_${c}_${b}_$r.txt" >/dev/null 2>&1; done; done
  for b in $B $N; do echo "== $c $b"; for r in 1 2; do awk '/^Pass 2/{exit} /^(LEX|INTERN|PP|FILE_SCOPE|FUNC_BODY|ENCODE|SUM_STAGES)/{printf "%s %.2f/%.2f/%.0f  ", $1, $2, $3, $6} END{print ""}' "out/$N/ab_${c}_${b}_$r.txt"; done; done
done
