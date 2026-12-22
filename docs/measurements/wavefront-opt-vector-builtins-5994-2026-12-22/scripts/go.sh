#!/bin/bash
cd "$(dirname "$0")" || exit 1
export EXCLUSIVE_OWNER=claude-5994-builtins EXCLUSIVE_TITLE="Vector builtins in buster-wf-opt (#5994), final head" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/5994
i=0; for h in "run.sh loops" "run.sh rad" "cost.sh sq0:20 sq2:20" "cost.sh rad0:15 rad2:10" "run.sh rad" "cost.sh sq0:20 sq2:20" "cost.sh rad0:15 rad2:10"; do i=$((i+1))
  ~/buster-fast-bench/exclusive.sh bash ./$h > h$i.txt 2> h$i.err; s=$?; echo "h$i exit $s $(date +%T)" >> log.txt; done
echo done >> log.txt
