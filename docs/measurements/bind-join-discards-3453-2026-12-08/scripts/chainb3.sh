#!/bin/bash
cd ~/buster-fast-bench/3453-claude-epic
M=a6babab21df2f3f190c7e9f119bebfdeaa607996
./mkb.sh bh6 $M bh6.patch
./gateb.sh gb2 2 bb4 bh5 bh6 > gateb-gb2.log 2>&1
echo done > chainb3.status
