#!/bin/bash
# run5.sh PAUSE_MS ROUNDS OUT NAME...: wf_bench --linker's own hello_pie line on one lane, from its inputs' directory
D=$HOME/buster-fast-bench/6312-claude/cnt; I=$(ls -d $HOME/buster-fast-bench/linker-inputs/*/ | head -1); cd $I; export PAUSE_MS=$1; n=$2; o=$D/$3; shift 3
t=$(mktemp -d /dev/shm/c6312.XXXX); mkdir $t/b $t/b.src; for x in "$@"; do cp $D/$x $t/b.src/$x; done; mapfile -t line < hello_pie.line
cat /proc/loadavg > $o.state; s=$(date +%s); $D/counts5 $n $t/b $t/out "$@" -- "${line[@]}" --lanes=1 > $o; echo "exit $? held $(($(date +%s) - s)) s" >> $o.state; cat $o.state; rm -r "${t:?}"
