#!/bin/bash
# The trims apart, each with the de-aliased benchmark: bh9 (bh8 with the owners gathered), bh10 (v5), bh11 (bh8 with
# the symbols' later columns cleared after the batches); gate gb6 of bb5 and the four heads, three rounds.
cd ~/buster-fast-bench/3453-claude-epic
rm -f chainb7.status
M=a6babab21df2f3f190c7e9f119bebfdeaa607996
for v in bh9 bh10 bh11; do ./mkb.sh $v $M $v.patch; done
if [ "$(cat mkb-bh9.status)" = ok ] && [ "$(cat mkb-bh10.status)" = ok ] && [ "$(cat mkb-bh11.status)" = ok ]; then
    ./gateb.sh gb6 3 bb5 bh8 bh9 bh10 bh11 > gateb-gb6.log 2>&1
fi
echo done > chainb7.status
