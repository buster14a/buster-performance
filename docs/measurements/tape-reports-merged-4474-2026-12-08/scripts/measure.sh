#!/bin/bash
# #4474 takeover: main (3611296b) and the PR merged with it, both Release for znver5, each list twice in turn (base,
# head, base, head), one hold a run of stat.sh. As #4403's 4403-measure.sh in 3743-opencode-gbs.
D=~/buster-fast-bench/4403-claude
cd $D
export EXCLUSIVE_OWNER=claude-4474 EXCLUSIVE_TITLE="PR #4474 takeover: tape reports, merged tree" EXCLUSIVE_LINK=https://github.com/buster14a/buster/pull/4474
X=~/buster-fast-bench/exclusive.sh
O=/dev/shm/claude-4403/o
mkdir -p $O/{sqlite,rad,lua,musl,muslw,empty} results/4474
: > $O/empty/e.c
rm -f results/4474/*.txt results/4474/done
runs() { case $1 in musl*) echo 10;; *) echo 20;; esac; }
for n in musl muslw sqlite lua empty; do
    for turn in 1 2; do
        for arm in base head; do
            COMPILER=$D/$arm/build/compiler timeout -k 5 540 $X ./stat.sh $n $(runs $n) bails > results/4474/stat-$n-$arm-$turn.txt 2>&1
        done
    done
done
for arm in base head; do (cd $D/$arm && git log --oneline -1 && sha256sum build/compiler); done > results/4474/builds.txt
echo DONE > results/4474/done
