#!/usr/bin/env bash
export EXCLUSIVE_OWNER=claude-enum-5297 EXCLUSIVE_TITLE="Buster performance proposal review" EXCLUSIVE_LINK="https://claude.ai/code/session_01TiDLntV2YdkBLD57X5KU59"
D="$HOME/buster-fast-bench/5297-enum-claude"; X="$HOME/buster-fast-bench/exclusive.sh"; mkdir -p "$D/out"; cd "$D"
run() { "$X" timeout -k 5 110 bash "$@"; rc=$?; echo "$* exit $rc"; }
run build.sh
for p in 0 48 1040; do run pair.sh $p raddbg radbin lnk; run pair.sh $p sqlite shell; done
run stat.sh raddbg radbin
echo QUEUE DONE
