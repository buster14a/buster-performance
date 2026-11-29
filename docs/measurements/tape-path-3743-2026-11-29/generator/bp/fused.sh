#!/bin/bash
# fused.sh NAME [diag]: on benchpress, the fused harness built from int/src-NAME (the generator's tree) and measured
# by the integration's prof.sh; with diag, the event groups of diag.sh too. Each step a hold of the lock.
G=~/buster-fast-bench/3743-claude/gen; W=~/buster-fast-bench/3743-claude/int
name=$1
mkdir -p $G/results
$G/lock.sh "fused build $name" $W/mk.sh $name > $G/results/fused-$name-build.log 2>&1 || { echo build failed; tail -5 $G/results/fused-$name-build.log; exit 1; }
$G/lock.sh "fused profile $name" $W/prof.sh $name > $G/results/fused-$name.log 2>&1
if [ "$2" = diag ]; then $G/diag.sh $name; fi
touch $G/results/fused-$name.done
