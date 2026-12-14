#!/bin/bash
# #3826: #3762's 8 KB harness with the kernels' object at four placements (0, 16, 32, 48 bytes past a 64-byte boundary),
# main, the candidate and clang -O2, at znver5 and x86-64 (whose main and cand objects are the same bytes: a control),
# built by ../../short-trip-matmul-registers-3479-2026-11-30/full/build-full.sh. Each round is one locked run of all 24
# images, the side first rotating. Usage: ./run-full.sh ROUNDS
set -euo pipefail
cd "$(dirname "$0")"
export EXCLUSIVE_OWNER=claude-3826 EXCLUSIVE_TITLE="GitHub issue #3826: Tier 1 vzeroupper (8 KB harness)" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3826
(cd full-images && sha256sum -c --quiet images.sha256)
mkdir -p results-full
cat > round-full.sh <<'INNER'
#!/bin/bash
set -eu
round=$1
for arch in znver5 x86-64; do
 for pad in 0 16 32 48; do
  case $(( (round + pad / 16) % 3 )) in 0) sides="main cand clang";; 1) sides="cand clang main";; *) sides="clang main cand";; esac
  for side in $sides; do
   out=results-full/$side-$arch-$pad-$round.txt
   taskset -c 2 ./full-images/harness-$side-$arch-$pad all 0 > $out 2> ${out%.txt}.err
   test "$(wc -l < $out)" -eq 25
  done
 done
done
INNER
chmod +x round-full.sh
for round in $(seq 1 "$1"); do
 "$HOME/buster-fast-bench/exclusive.sh" timeout 300 ./round-full.sh $round
 sleep 10
done
echo done > results-full/DONE
