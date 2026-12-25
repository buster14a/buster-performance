#!/bin/bash
# camp.sh BIN FIRST LAST NAME: campaign and harness
cd /tmp/claude-0/s/784911910304/scratchpad/t/ordfz
T=$1 N=1000000 python3 run3.py $2 $3 60 > $4.txt 2>&1
grep "^[0-9]" $4.txt | grep -v incomplete > $4.sum; grep incomplete $4.txt | head -20 >> $4.sum
./hp.sh $4.txt 60 20000 1500 200 > $4.harm 2>&1
grep "^[0-9]\{4,\}.c\|zz" $4.txt | head -1
rm -f w3/[0-9]*.c w3/[0-9]*.o
echo done >> $4.sum
