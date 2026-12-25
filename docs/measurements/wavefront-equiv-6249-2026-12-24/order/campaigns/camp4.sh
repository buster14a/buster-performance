#!/bin/bash
# camp4.sh BIN FIRST LAST COUNT NAME: gen4's functions, and what the proved twists do when they run, with more tries for what is left
cd /tmp/claude-0/s/784911910304/scratchpad/t/ordfz
T=$1 nice -n 19 python3 run4.py $2 $3 $4 > $5.txt 2>&1
grep "^suspect" $5.txt | cut -d' ' -f2,3 > $5.sus
./harmp.sh $5.sus $4 60 3000 3 > $5.h1; grep "^[0-9]" $5.h1 > $5.s2
./harmp.sh $5.s2 $4 20000 1500 3 > $5.h2
grep -v "^suspect" $5.txt; echo "$(grep -c . $5.sus) proved twists; $(tail -1 $5.h1); $(tail -1 $5.h2)"; grep "^[0-9]" $5.h2
