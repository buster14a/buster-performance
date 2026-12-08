#!/bin/bash
cd ~/buster-fast-bench/3453-claude-epic
M=a6babab21df2f3f190c7e9f119bebfdeaa607996
./mkb.sh bb3 $M bb3.patch
./mkb.sh bb4 $M bb3.patch bb4-view.patch
./mkb.sh bh5 $M bh5.patch
./gateb.sh gb1 3 bb3 bb4 bh5 > gateb-gb1.log 2>&1
echo done > chainb1.status
