#!/bin/bash
cd ~/buster-fast-bench/4482-claude || exit 1
./shifts2.sh b h
./gater2.sh g2 3 b h
echo done > rf/gates2.status
