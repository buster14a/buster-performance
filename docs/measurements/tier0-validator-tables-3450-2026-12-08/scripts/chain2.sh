#!/bin/bash
cd ~/buster-fast-bench/3450-claude-epic || exit 1
./mkc.sh census2 && [ "$(cat mk-census2.status)" = ok ] && ./census.sh c2 census2
echo done > chain2.status
