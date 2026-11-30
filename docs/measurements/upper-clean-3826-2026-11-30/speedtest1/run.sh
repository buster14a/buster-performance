#!/bin/bash
# #3826: speedtest1 by main and the candidate at znver5, with and without the loop vectorizer, 8 placements. Each round
# is one locked run of every placement and all four builds, the order rotating; perf stat counts user instructions and
# cycles on CPU 2. Usage: ./run.sh ROUNDS
set -euo pipefail
cd "$(dirname "$0")"
export EXCLUSIVE_OWNER=claude-3826 EXCLUSIVE_TITLE="GitHub issue #3826: Tier 1 vzeroupper (speedtest1)" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3826
sha256sum -c --quiet images.sha256
mkdir -p results
cat > round.sh <<'INNER'
#!/bin/bash
set -u
round=$1
builds=(base-vec base-novec cand-vec cand-novec)
for pad in 0 16 32 48 64 80 96 112; do
  for k in 0 1 2 3; do
    b=${builds[$(( (k + round + pad / 16) % 4 ))]}
    rm -rf db; mkdir db
    perf stat -x, -e instructions:u,cycles:u -o results/st-$b-$pad-$round.perf taskset -c 2 ./bin/st-$b-$pad --shrink-memory --reprepare --stats --journal wal --size 5 --heap 40000000 64 --testset mix1 db/t.db > results/st-$b-$pad-$round.out 2>&1
    echo "$b $pad $round $?" >> results/status.txt
  done
done
INNER
chmod +x round.sh
for round in $(seq 1 "$1"); do
  "$HOME/buster-fast-bench/exclusive.sh" timeout 400 ./round.sh $round
  sleep 10
done
echo done > results/DONE
