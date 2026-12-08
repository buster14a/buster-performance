#!/bin/bash
# #4403: the branch's base (ed4b2de1c) and its head, both Release for znver5, each list twice in turn (base, head,
# base, head), one hold a run of stat.sh.
D=~/buster-fast-bench/3743-opencode-gbs
cd $D
export EXCLUSIVE_OWNER=opencode-fable-4403 EXCLUSIVE_TITLE="tape reports -Wshift-op-parentheses (#4403)" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/4403
X=~/buster-fast-bench/exclusive.sh
O=/dev/shm/opencode-gbs/o
mkdir -p $O/{sqlite,rad,lua,musl,muslw,empty} results/4403
: > $O/empty/e.c
rm -f results/4403/*.txt results/4403/done
runs() { case $1 in musl*) echo 10;; *) echo 20;; esac; }
for n in musl muslw sqlite lua empty; do
    for turn in 1 2; do
        for arm in base head; do
            COMPILER=$D/4403-$arm/build/compiler $X ./stat.sh $n $(runs $n) bails > results/4403/stat-$n-$arm-$turn.txt 2>&1
        done
    done
done
for arm in base head; do (cd $D/4403-$arm && git log --oneline -1 && sha256sum build/compiler); done > results/4403/builds.txt
echo DONE > results/4403/done
