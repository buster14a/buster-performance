#!/bin/bash
# #3826: main.c's and sqlite3.c's --tier1 -c compiles at -march=znver5 by main's compiler (base) and the candidate's
# (cand), both built on the 9700X (BUSTER_HOST_ARCH=znver5, Release). Each round is one locked run: every compile of
# both builds, the order alternating, perf stat's user instructions and cycles on CPU 2.
# Usage: ./run.sh BASE_TREE CAND_TREE SQLITE_DIR ROUNDS   (results in results/)
set -euo pipefail
cd "$(dirname "$0")"
export EXCLUSIVE_OWNER=claude-3826 EXCLUSIVE_TITLE="GitHub issue #3826: Tier 1 vzeroupper (compile time)" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3826
base=$(realpath "$1"); cand=$(realpath "$2"); sqlite=$(realpath "$3"); rounds=$4
mkdir -p results
cat > round.sh <<INNER
#!/bin/bash
set -u
round=\$1
for k in 0 1 2 3 4 5; do
  if (( (round + k) % 2 == 0 )); then order="base cand"; else order="cand base"; fi
  for who in \$order; do
    tree=$base; [ \$who = cand ] && tree=$cand
    cd \$tree
    perf stat -x, -e instructions:u,cycles:u -o $PWD/results/main-\$who-\$round-\$k.perf taskset -c 2 build/compiler --tier1 --lanes 1 -c -march=znver5 -Isrc -fwrapv -funsigned-char -fno-strict-aliasing src/buster/compiler/main.c -o /tmp/claude-3826-main-\$who.o
    echo "main \$who \$round \$k \$?" >> $PWD/results/status.txt
    perf stat -x, -e instructions:u,cycles:u -o $PWD/results/sqlite-\$who-\$round-\$k.perf taskset -c 2 build/compiler --tier1 --lanes 1 -c -march=znver5 -DSQLITE_THREADSAFE=0 $sqlite/sqlite3.c -o /tmp/claude-3826-sqlite-\$who.o
    echo "sqlite \$who \$round \$k \$?" >> $PWD/results/status.txt
  done
done
INNER
chmod +x round.sh
for round in $(seq 1 "$rounds"); do
  "$HOME/buster-fast-bench/exclusive.sh" timeout 500 ./round.sh $round
  sleep 10
done
echo done > results/DONE
