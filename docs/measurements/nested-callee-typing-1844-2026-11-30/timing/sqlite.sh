#!/bin/bash
# -fsyntax-only of the frozen corpus's sqlite3.c, main's executable against the change's, alternating, pinned to CPU 2,
# 11 runs each: the fastest and the median, in milliseconds.
d=~/buster-fast-bench/1844-claude-nested
c=/var/lib/buster-9700x/corpora/preprocessor-391e729af658/sqlite
echo "== before: $(cat /proc/loadavg)"; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -6
for tree in main new; do taskset -c 2 $d/$tree/build/compiler -fsyntax-only -I $c $c/sqlite3.c > $d/sqlite-$tree.txt 2>&1; echo "$tree exit $? bytes $(wc -c < $d/sqlite-$tree.txt)"; done
cmp -s $d/sqlite-main.txt $d/sqlite-new.txt && echo "# same output" || echo "# OUTPUT DIFFERS"
main=""; new=""
for r in 1 2 3 4 5 6 7 8 9 10 11; do
  for tree in main new; do
    s=$(date +%s%N); taskset -c 2 $d/$tree/build/compiler -fsyntax-only -I $c $c/sqlite3.c > /dev/null 2>&1; e=$(date +%s%N)
    if [ $tree = main ]; then main="$main $(( (e - s) / 1000 ))"; else new="$new $(( (e - s) / 1000 ))"; fi
  done
done
for tree in main new; do
  if [ $tree = main ]; then v=$main; else v=$new; fi
  echo $v | tr ' ' '\n' | sort -n | awk -v t=$tree '{ x[NR] = $1 } END { printf "%s\tmin %.1f ms\tmedian %.1f ms\n", t, x[1] / 1000, x[6] / 1000 }'
done
echo "raw main:$main"; echo "raw new:$new"
echo "== after: $(cat /proc/loadavg)"; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -6
