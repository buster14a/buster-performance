#!/usr/bin/env bash
# #5332 round 2: rebased head (0fe542cf) vs main d2ca3f78.
set -u
R=$HOME/buster-fast-bench/5332-claude/r2
cd $R
[ -d base ] || git clone -q https://github.com/buster14a/buster.git base
(cd base && git fetch -q origin main && git checkout -q d2ca3f78379a684968e26087855f9583f8f50a9b && git log --oneline -1)
rm -rf head && git clone -q base head && (cd head && git -c user.name=x -c user.email=x@x am -q ../head2.patch && git log --oneline -1) || exit 1
./gates.sh; cat status
cd $R/tmp_head && n=0; d=0; for o in $(find . -name "*.o" | sort); do n=$((n+1)); if ! cmp -s "$o" "../tmp_base/$o"; then d=$((d+1)); echo "DIFFERS $o"; fi; done; echo "OBJECTS $d of $n differ"
cd $R && ./bench.sh
./stages8.sh
echo R2-ALL-DONE
