#!/bin/bash
# compare.sh: base's and head's callgrind totals per program, and per function (fnmap.py) where they differ.
cd $(dirname $(readlink -f $0))
printf '%-11s %15s %15s %12s %8s\n' program base head head-base percent
for p in st calls tables strings arithmetic closures; do
    b=$(awk '/PROGRAM TOTALS/ {gsub(",", "", $1); print $1}' cg-base/$p.functions.txt); h=$(awk '/PROGRAM TOTALS/ {gsub(",", "", $1); print $1}' cg-head/$p.functions.txt)
    awk -v p=$p -v b=$b -v h=$h 'BEGIN { printf "%-11s %15d %15d %12d %+7.3f%%\n", p, b, h, h - b, 100 * (h - b) / b }'
done
for p in st calls tables strings arithmetic closures; do
    bin=lua; [ $p = st ] && bin=speedtest1
    python3 -I fnmap.py cg-base/$bin cg-base/$p.functions.txt > cg-base/$p.byfn.txt
    python3 -I fnmap.py cg-head/$bin cg-head/$p.functions.txt > cg-head/$p.byfn.txt
    echo "== $p: functions that moved by 1,000 or more"
    join -1 2 -2 2 -a 1 -a 2 -e 0 -o 0,1.1,2.1 <(sort -k2 cg-base/$p.byfn.txt) <(sort -k2 cg-head/$p.byfn.txt) | awk '$1 !~ /^(binary|lib):/ {d=$3-$2; if (d >= 1000 || d <= -1000) printf "  %-32s %13d %13d %+11d\n", $1, $2, $3, d}' | sort -k4 -n
done
