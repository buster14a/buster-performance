#!/bin/bash
# #3479's close-out: speedtest1 at znver5 with and without the loop vectorizer, 8 placements. Each round is one locked run
# of every placement and both sides, the side first alternating; perf stat counts user instructions and cycles on CPU 2.
# Usage: ./run.sh ROUNDS
set -euo pipefail
cd "$(dirname "$0")"
export EXCLUSIVE_OWNER=claude-3479-k3o EXCLUSIVE_TITLE="GitHub issue #3479: close-out (speedtest1 vectorizer cost)" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3479
sha256sum -c --quiet images.sha256
mkdir -p results
cat > round.sh <<'INNER'
#!/bin/bash
set -u
round=$1
for pad in 0 16 32 48 64 80 96 112; do
  if (( (round + pad / 16) % 2 == 0 )); then sides="vec novec"; else sides="novec vec"; fi
  for side in $sides; do
    rm -rf db; mkdir db
    perf stat -x, -e instructions:u,cycles:u -o results/st-$side-$pad-$round.perf taskset -c 2 ./bin/st-$side-$pad --shrink-memory --reprepare --stats --journal wal --size 5 --heap 40000000 64 --testset mix1 db/t.db > /dev/null 2>&1
  done
done
INNER
chmod +x round.sh
for round in $(seq 1 "$1"); do
  "$HOME/buster-fast-bench/exclusive.sh" timeout 300 ./round.sh $round
  sleep 10
done
echo done > results/DONE
