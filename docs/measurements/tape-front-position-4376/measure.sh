#!/bin/sh
D=$HOME/buster-fast-bench/4376-claude
export EXCLUSIVE_OWNER=claude-4376 EXCLUSIVE_TITLE='Tape front position 4376' EXCLUSIVE_LINK='https://github.com/buster14a/buster/issues/4376'
cd $D
out=$D/results.tsv
: > $out
for t in before after; do
  for f in names20k names80k names320k ctl20k ctl80k ctl320k; do
    src=$f.c
    case $f in ctl*) src=$f.c;; esac
    $HOME/buster-fast-bench/exclusive.sh sh -c "taskset -c 2 perf stat -x, -e cycles:u,instructions:u -o $D/perf-$t-$f.txt $D/$t/build/compiler -c -w $D/$src -o $D/$t-$f.o; echo \$? > $D/rc-$t-$f.txt" 
    echo $t $f $(cat $D/perf-$t-$f.txt | grep -E 'cycles|instructions' | tr '\n' ' ') >> $out
  done
done
echo done >> $out
