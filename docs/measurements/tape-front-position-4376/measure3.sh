#!/bin/bash
D=$HOME/buster-fast-bench/4376-claude
export EXCLUSIVE_OWNER=claude-4376 EXCLUSIVE_TITLE='Tape front position 4376' EXCLUSIVE_LINK='https://github.com/buster14a/buster/pull/4421'
X=$HOME/buster-fast-bench/exclusive.sh
out=$D/results3.tsv
: > $out
$X bash -c "cd $D/main && ./build.sh --config Release > $D/main-build.log 2>&1"; echo "main-build $?" >> $out
for f in names20k names80k names320k ctl20k ctl80k ctl320k; do
  for t in main after; do
    $X bash -c "taskset -c 2 perf stat -x, -e cycles:u,instructions:u -o $D/p3-$t-$f.txt $D/$t/build/compiler -c -w $D/$f.c -o $D/m3-$t-$f.o; echo \$? > $D/rc3-$t-$f.txt"
    echo $t $f rc=$(cat $D/rc3-$t-$f.txt) $(grep -E 'cycles|instructions' $D/p3-$t-$f.txt | cut -d, -f1,3 | tr '\n' ' ') >> $out
  done
  cmp -s $D/m3-main-$f.o $D/m3-after-$f.o && echo $f identical >> $out || echo $f differs >> $out
done
echo done >> $out
