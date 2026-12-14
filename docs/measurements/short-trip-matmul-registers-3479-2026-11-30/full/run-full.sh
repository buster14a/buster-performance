#!/bin/bash
# #3479: the 8 KB harness with the kernels' object at four placements (0, 16, 32, 48 bytes past a 64-byte boundary),
# main, the candidate and clang, both targets. Each round is one locked run of all 24 images, in an order that rotates
# the side first. Usage: ./run-full.sh ROUNDS
set -euo pipefail
cd "$(dirname "$0")"
export EXCLUSIVE_OWNER=claude-3479-k3o EXCLUSIVE_TITLE="GitHub issue #3479: matmul_f32 short calls (registers)" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3479
sha256sum -c --quiet images.sha256
rm -rf results; mkdir -p results
cat > round.sh <<'INNER'
#!/bin/bash
set -eu
round=$1
for arch in znver5 x86-64; do
 for pad in 0 16 32 48; do
  case $(( (round + pad / 16) % 3 )) in 0) sides="main cand clang";; 1) sides="cand clang main";; *) sides="clang main cand";; esac
  for side in $sides; do
   out=results/$side-$arch-$pad-$round.txt
   taskset -c 2 ./harness-$side-$arch-$pad all 0 > $out 2> ${out%.txt}.err
   test "$(wc -l < $out)" -eq 25
  done
 done
done
INNER
chmod +x round.sh
for round in $(seq 1 "$1"); do
 "$HOME/buster-fast-bench/exclusive.sh" timeout 300 ./round.sh $round
 sleep 10
done
echo done > results/DONE
