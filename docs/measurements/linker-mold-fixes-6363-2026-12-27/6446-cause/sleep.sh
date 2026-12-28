#!/bin/bash
ulimit -c 0; H=~/buster-fast-bench; D=$H/6363-claude/diag; I=$H/linker-inputs/f5cf1c344517031c; R=/dev/shm/claude-6363-diag; mkdir -p $R; cd $I || exit 1
for v in $(env | sed -n "s/^\(BUSTER_[A-Z_]*\)=.*/\1/p"); do unset "$v"; done
mapfile -t W < synth_g.line; W=("${W[@]/#@OUT@/$R/out}"); : > $R/main.txt; : > $R/flag.txt
for r in 1 2 3 4; do for b in main flag; do for p in p0 p1 p2 p3; do
  perf record -q -e context-switches -c 1 -g -o $R/p -- bash -c "for i in 1 2 3 4 5 6 7 8 9 10; do \"\$@\" > /dev/null || exit 1; done" x "$D/bin/$b-$p" "${W[@]}" > /dev/null 2>&1
  perf script -i $R/p -F comm,tid,ip,sym 2>/dev/null >> $R/$b.txt; done; done; done
cp $R/main.txt $D/sleep-main.txt; cp $R/flag.txt $D/sleep-flag.txt; rm -f $R/out $R/p $R/p.old $R/e $R/main.txt $R/flag.txt; rmdir $R; echo done
