# ROW ROUNDS NOISE OUTLIER HOLD: the truth from 128 cells and the mean over 24 small pools
export ROW=$1 ROUNDS=$2 NOISE=$3 OUT=$4 HOLD=$5
one() { MAKE=$1 MAKESEED=$2 BOOT=$3 ./sim /dev/null $4 5,8,11,14,17,20 5 5 15 4 v 2>/dev/null | grep "cells drawn" | sed -E 's/.*equal passes ([0-9.]+) in +([0-9]+) s \| 1% passes ([0-9.]+), 1.5% ([0-9.]+), 2% ([0-9.]+), found ([0-9.]+) ([0-9.]+)/\1 \2 \3 \4 \6 \7/'; }
echo "$1 noise $3 outlier $4 hold $5"
echo "  truth (4 pools of 128): $(for s in 1 2 3 4; do one 128 $s 1 2500; done | awk '{for(i=1;i<=6;i++)t[i]+=$i;n++}END{for(i=1;i<=6;i++)printf "%.3f ",t[i]/n}')"
for n in 5 8 24; do echo "  mean of 24 pools of $n: $(for s in $(seq 11 34); do one $n $s 10 40; done | awk '{for(i=1;i<=6;i++)t[i]+=$i;n++}END{for(i=1;i<=6;i++)printf "%.3f ",t[i]/n}')"; done
