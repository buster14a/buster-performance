#!/bin/bash
cd ~/buster-fast-bench/4482-claude || exit 1
./gater.sh g1 3 b h g
./linkr.sh l1 5 b h g
echo done > rf/gates.status
