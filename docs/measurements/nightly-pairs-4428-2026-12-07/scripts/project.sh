#!/bin/bash
# Projects #4428's planner (buster#4450) onto main's real states: the plan as of now, after tonight's snapshot completes,
# and after the next cycle's first pair completes with no moves.
# Usage: project.sh NIGHTLY_TOOL INPUTS OUT
#   NIGHTLY_TOOL: cc -std=c17 -O2 -fno-strict-aliasing -I tools/ci -o nightly tools/ci/nightly.c, at the PR's head
#   INPUTS: a directory with states.tsv (states.sh), facts.tsv (the 9700x.yml runs of the last 14 days, as nightly.sh's load_runs
#           writes them), ledger.tsv (the PR's coordinator dry run's ledger: its CI artifact nightly-dry-run-1)
set -euo pipefail
# The record keeps the inputs as .xz: xz -dk inputs/*.xz first (inputs/SHA256SUMS has the decompressed files' hashes).
tool=$1 in=$2 out=$3
mkdir -p "$out"
t() { date -u -d "$1" +%s; }
pin=d33112448b4f83bd451a0db5b1c1ccf570276573   # the 8 December cycle's pin (coordinator run 47916255947)
head=a6babab21df2f3f190c7e9f119bebfdeaa607996  # main's head at 22:08 UTC, standing in for the 9 December pin
host='9700X/6.18.50-2-lts/0xb404038/gcc-16.2.1/glibc_2.44/sw-b5a1fef553d0fd0e'
protocol=c9ed78ed9191ac97f2d0242e54faea7a61f32347
: > "$out/empty.tsv"
# The dry run pinned main's head at 22:29 UTC; the real coordinator pinned d33112448 at 20:53 UTC.
sed "s/^cycle\t2026-12-08\t.*/cycle\t2026-12-08\t$pin\t47916255947\t$(t 2026-12-07T20:53:30Z)/" "$in/ledger.tsv" > "$out/now.tsv"
# Tonight's snapshot completes (its worker predates #4432: its record names no base).
{ cat "$out/now.tsv"
  printf 'run\t99000000001\t1\t%s\tworkflow_dispatch\tsnapshot\t20261208.47916255947.10001.admit\t%s\t%s\tnone\tadmit\tfull\tcomplete\t-\t%s\t%s\t-\t-\n' \
      "$pin" "$(t 2026-12-08T01:05Z)" "$(t 2026-12-08T02:40Z)" "$host" "$protocol"; } > "$out/tonight.tsv"
# The next cycle's snapshot completes, paired with tonight's, recording no moves.
{ cat "$out/tonight.tsv"
  printf 'cycle\t2026-12-09\t%s\t99000000002\t%s\n' "$head" "$(t 2026-12-08T21:00Z)"
  printf 'run\t99000000003\t1\t%s\tworkflow_dispatch\tsnapshot\t20261209.99000000002.10001.admit\t%s\t%s\tnone\tadmit\tfull\tcomplete\t-\t%s\t%s\t-\t%s\n' \
      "$head" "$(t 2026-12-09T01:05Z)" "$(t 2026-12-09T02:40Z)" "$host" "$protocol" "$pin"; } > "$out/pair.tsv"
for step in now:2026-12-07T22:45Z tonight:2026-12-08T07:30Z pair:2026-12-09T07:30Z; do
    name=${step%%:*} when=${step#*:}
    "$tool" plan --states "$in/states.tsv" --ledger "$out/$name.tsv" --facts "$in/facts.tsv" --now "$(t "$when")" --main "$head" \
        --mode dry-run --coordinator 1 --sequence 10001 --pending "$out/empty.tsv" --refs "$out/empty.tsv" \
        --report "$out/report-$name.md" --override '' --earlier 0 --preparations 3 --refused "$out/empty.tsv" > "$out/plan-$name.tsv"
done
rm -f "$out/now.tsv" "$out/tonight.tsv" "$out/pair.tsv" "$out/empty.tsv"
