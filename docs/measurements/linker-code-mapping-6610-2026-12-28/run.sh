#!/bin/bash
# on the 9700X, one hold for each argument: LINK:SECONDS[,LINK:SECONDS]; waits its turn
D=~/buster-fast-bench/6363-claude/arms; cd $D
export EXCLUSIVE_OWNER=claude-6610 EXCLUSIVE_TITLE="buster-ld: map the code before the lanes start (#6610), one trial" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/6610
for hold in "$@"; do
    c="set -e"; for t in ${hold//,/ }; do c="$c; ./arms.sh $D ${t%:*} ${t#*:} $D/${t%:*}-2.txt main head main-map head-map"; done
    ~/buster-fast-bench/exclusive.sh timeout -k 5 115 bash -c "$c" || { echo "$hold failed"; exit 1; }; echo "$hold done $(date -u +%T)"; sleep 60
done
echo all complete
