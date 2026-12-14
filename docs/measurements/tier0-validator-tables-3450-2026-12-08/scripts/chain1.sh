#!/bin/bash
cd ~/buster-fast-bench/3450-claude-epic || exit 1
./setup.sh 6cecb35aa && [ "$(cat setup.status)" = ok ] && ./mkc.sh census && [ "$(cat mk-census.status)" = ok ] && ./census.sh c1 census
echo done > chain1.status
