#!/bin/bash
cd "$(dirname "$0")"
export EXCLUSIVE_OWNER=5855-claude EXCLUSIVE_TITLE="Fix #5855: alias on objects" EXCLUSIVE_LINK=https://github.com/buster14a/buster/pull/5887
for k in sqlite lua musl; do echo "== $k"; ~/buster-fast-bench/exclusive.sh ./run.sh $k; echo "exit $?"; done
echo ALLDONE
