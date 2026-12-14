#!/bin/bash
S=/tmp/claude-0/s/088835983725/scratchpad
cd $S/wt-m2 || exit 1
./build.sh > $S/m2/build.log 2>&1; echo "build $?" > $S/m2/status
n=$(wc -l < $S/m2/mutants.txt)
q=$(( (n + 3) / 4 ))
for k in 0 1 2 3; do
    ( $S/m2/run.sh $S/wt-m2/build/compiler $((k * q + 1)) $(( (k + 1) * q < n ? (k + 1) * q : n )) > $S/m2/results-$k.txt 2> $S/m2/results-$k.err ) &
done
wait
cat $S/m2/results-[0-3].txt > $S/m2/results.txt
echo done >> $S/m2/status
