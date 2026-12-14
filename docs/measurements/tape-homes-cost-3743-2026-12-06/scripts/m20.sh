#!/bin/bash
# m20.sh: m19's compile again, the trees at main c968022b alone (revert2, main2, final), 16 rounds; then G1's compile
# that m19 did not run (compile.sh was not executable): sqlite3.c, Lua's units, an empty unit 500 times, 11 rounds, and
# musl's units, 5, by direct, revert2, main2 and final.
set -uo pipefail
H=$HOME/buster-fast-bench/3743-claude-homes-cost
cd $H
chmod +x rt/*.sh
scripts/sweep.sh m20 16 revert2 main2 final
for corpus in sqlite lua empty; do rt/compile.sh $corpus 11 direct revert2 main2 final; done
rt/compile.sh musl 5 direct revert2 main2 final
echo m20-done
