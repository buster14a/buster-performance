#!/bin/bash
D=$(cd "$(dirname "$0")" && pwd)
cd "$D/out"
for ev in cycles:u instructions:u; do
for arm in base head v3; do
  taskset -c 2 perf record -q -e $ev -c 20011 -o p2.data "$D/bin/b2_${arm}_p0" --dump "$D/inputs/sqlite3.wfir" --kernel all --iters 10 > /dev/null 2>&1 || echo "record $arm failed"
  perf report -i p2.data -n --no-children --sort symbol --stdio 2>/dev/null | grep -E "^ +[0-9]" | head -40 > p2_${arm}_${ev%%:*}.txt
  rm -f p2.data
done
done
echo "prof2 exit 0"
