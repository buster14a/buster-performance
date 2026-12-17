#!/usr/bin/env bash
# #5332 round 4: rebased head (7e85ece4) vs main e994f006.
set -u
R=$HOME/buster-fast-bench/5332-claude/r4
cd $R
[ -d base ] || git clone -q https://github.com/buster14a/buster.git base
(cd base && git fetch -q origin main && git checkout -q e994f0063e567c44ce8ab0da8df041ca8ed90134 && git log --oneline -1)
rm -rf head && git clone -q base head && (cd head && git -c user.name=x -c user.email=x@x am -q ../head5.patch && git log --oneline -1) || exit 1
./gates.sh; cat status
cd $R/tmp_head && n=0; d=0; for o in $(find . -name "*.o" | sort); do n=$((n+1)); if ! cmp -s "$o" "../tmp_base/$o"; then d=$((d+1)); echo "DIFFERS $o"; fi; done; echo "OBJECTS $d of $n differ"
cd $R && ./bench.sh
./stages8.sh
echo R4-ALL-DONE
