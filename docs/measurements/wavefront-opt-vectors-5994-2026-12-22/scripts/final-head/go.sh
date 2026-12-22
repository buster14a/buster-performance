#!/bin/bash
cd "$(dirname "$0")" || exit 1
export EXCLUSIVE_OWNER=claude-5994-vectors EXCLUSIVE_TITLE="Compile cost of vectors in buster-wf-opt (#6054)" EXCLUSIVE_LINK=https://github.com/buster14a/buster/pull/6054
i=0; for h in "sq0:20 sq2:20" "rad0:15 rad2:10" "sq0:20 sq2:20" "rad0:15 rad2:10"; do i=$((i+1))
  ~/buster-fast-bench/exclusive.sh bash ./cost.sh $h > h$i.txt 2> h$i.err; s=$?; echo "h$i exit $s $(date +%T)" >> log.txt; done
echo done >> log.txt
