#!/bin/sh
D=$HOME/buster-fast-bench/4376-claude
export EXCLUSIVE_OWNER=claude-4376 EXCLUSIVE_TITLE='Tape front position 4376' EXCLUSIVE_LINK='https://github.com/buster14a/buster/issues/4376'
cd $D
out=$D/results2.tsv
: > $out
for f in ctl20k ctl80k ctl320k; do
  for t in before after; do
    $HOME/buster-fast-bench/exclusive.sh sh -c "taskset -c 2 perf stat -x, -e cycles:u,instructions:u -o $D/perf-$t-$f.txt $D/$t/build/compiler -c -w $D/$f.c -o $D/$t-$f.o; echo \$? > $D/rc-$t-$f.txt"
    echo $t $f rc=$(cat $D/rc-$t-$f.txt) $(grep -E 'cycles|instructions' $D/perf-$t-$f.txt | cut -d, -f1,3 | tr '\n' ' ') >> $out
  done
done
for f in names20k names80k names320k; do
  $HOME/buster-fast-bench/exclusive.sh sh -c "taskset -c 2 perf stat -x, -e cycles:u,instructions:u -o $D/perf-after-$f.txt $D/after/build/compiler -c -w $D/$f.c -o $D/after-$f.o; echo \$? > $D/rc-after-$f.txt"
  echo after $f rc=$(cat $D/rc-after-$f.txt) $(grep -E 'cycles|instructions' $D/perf-after-$f.txt | cut -d, -f1,3 | tr '\n' ' ') >> $out
done
$HOME/buster-fast-bench/exclusive.sh sh -c "cd $D/after && timeout -k 5 1500 ./build/compiler test-tape > $D/test-tape-after.log 2>&1; echo \$? > $D/rc-test-tape-after.txt"
echo test-tape-after rc=$(cat $D/rc-test-tape-after.txt) >> $out
echo done >> $out
