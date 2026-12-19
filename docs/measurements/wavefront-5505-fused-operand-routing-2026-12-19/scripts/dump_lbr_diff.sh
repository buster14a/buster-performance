#!/usr/bin/env bash
set -euo pipefail
RAW="$HOME/buster-fast-bench/5505-agy/raw/part2/sqlite3"
for arm in stock pA pB pC; do
  echo "=== TOP 20 LBR MISPREDICT PCs: $arm ==="
  perf script -i "$RAW/lbr_${arm}.data" -F brstack 2>/dev/null | python3 -c '
import sys, collections
cnt = collections.Counter()
tot = 0
for line in sys.stdin:
    parts = line.split()
    for p in parts:
        # brstack entry: from/to/P_or_M/...
        fs = p.split("/")
        if len(fs) >= 3 and fs[2] == "M":
            cnt[fs[0]] += 1
            tot += 1
            break
print(f"total_M_first={tot}")
for pc, c in cnt.most_common(20):
    print(f"{c:6d} ({100*c/max(1,tot):5.2f}%) {pc}")
' | while read -r line; do
    if [[ "$line" == total* ]]; then echo "$line"; continue; fi
    pc=$(echo "$line" | awk '{print $3}')
    sym=$(llvm-symbolizer -e "$HOME/buster-fast-bench/5505-agy/bin/buster-wf-cc-${arm}-p0-g" --inlines "$pc" 2>/dev/null | head -n 2 | tr '\n' ' ')
    echo "$line  $sym"
  done
done
