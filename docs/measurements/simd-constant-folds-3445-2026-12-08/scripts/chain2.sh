#!/bin/bash
cd ~/buster-fast-bench/3445-claude-epic || exit 1
rm -f chain2.status
./mkt.sh base
./mkt.sh v1 v1.patch
[ "$(cat mkt-base.status)" = ok ] && [ "$(cat mkt-v1.status)" = ok ] && ./pipeline.sh 1 6 v1
echo done > chain2.status
