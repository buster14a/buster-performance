#!/bin/bash
# Times -fsyntax-only on the nested-callee repros, main's executable against the change's, pinned to CPU 2, 5 runs each:
# the fastest and the median, in milliseconds.
d=~/buster-fast-bench/1844-claude-nested
cd $d/repro
echo "== before: $(cat /proc/loadavg)"; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -6
printf 'file\ttree\tmin_ms\tmedian_ms\texit\tbytes\n'
for f in proof-500 proof-1000 proof-2000 proof-4000 comma-500 comma-1000 comma-2000 comma-4000 generic-500 generic-1000 generic-2000 generic-4000 stmt-500 stmt-1000 stmt-2000 stmt-4000 comma-4000-nofall generic-4000-nofall stmt-4000-nofall; do
  for tree in main new; do
    times=""
    for r in 1 2 3 4 5; do
      s=$(date +%s%N); taskset -c 2 $d/$tree/build/compiler -fsyntax-only $f.c > out-$tree-$f.txt 2>&1; code=$?; e=$(date +%s%N)
      times="$times $(( (e - s) / 1000 ))"
    done
    echo $times | tr ' ' '\n' | sort -n | awk -v f=$f -v t=$tree -v c=$code -v b=$(wc -c < out-$tree-$f.txt) '{ v[NR] = $1 } END { printf "%s\t%s\t%.1f\t%.1f\t%s\t%s\n", f, t, v[1] / 1000, v[3] / 1000, c, b }'
  done
  cmp -s out-main-$f.txt out-new-$f.txt && echo "# $f: same output" || echo "# $f: OUTPUT DIFFERS"
done
echo "== after: $(cat /proc/loadavg)"; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -6
