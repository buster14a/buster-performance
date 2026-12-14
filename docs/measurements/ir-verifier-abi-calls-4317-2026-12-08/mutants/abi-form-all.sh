#!/bin/bash
S=/tmp/claude-0/s/088835983725/scratchpad
cd $S/wt-m2 || exit 1
./build.sh > $S/m4/build.log 2>&1; echo "build $?" > $S/m4/status
n=$(wc -l < $S/m4/mutants.txt)
q=$(( (n + 3) / 4 ))
for k in 0 1 2 3; do
    ( $S/m4/run.sh $S/wt-m2/build/compiler $((k * q + 1)) $(( (k + 1) * q < n ? (k + 1) * q : n )) > $S/m4/results-$k.txt 2> $S/m4/results-$k.err ) &
done
wait
cat $S/m4/results-[0-3].txt > $S/m4/results.txt
echo done >> $S/m4/status
