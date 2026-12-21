#!/bin/bash
D=$(cd "$(dirname "$0")" && pwd)
cd "$D/out"
for arm in base head; do
  taskset -c 2 perf record -q -e instructions:u -c 20011 -o prof_$arm.data "$D/bin/b2_${arm}_p0" --dump "$D/inputs/sqlite3.wfir" --kernel all --iters 10 > /dev/null 2>&1 || echo "record $arm failed"
  perf report -i prof_$arm.data --no-children --sort symbol --stdio 2>/dev/null | grep -E "^ +[0-9]" | head -30 > prof_$arm.txt
  rm -f prof_$arm.data
done
echo "prof exit 0"
