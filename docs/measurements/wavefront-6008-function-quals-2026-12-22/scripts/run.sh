#!/bin/bash
# run.sh GEN "DRIVER" "SEEDS" N OUT
here=$(cd "$(dirname "$0")" && pwd); d=$(mktemp -d); : > $d/diff; echo 0 > $d/n
for s in $3; do
  python3 $here/$1 $s $4 > $d/$s.c
  clang -w -O0 -o $d/ref $d/$s.c 2>$d/ce && $d/ref > $d/ref.txt || { echo "clang refuses $1 $s: $(grep -m1 error $d/ce)"; cp $d/$s.c /tmp/claude-0/s/568402275049/scratchpad/m/bad.c; continue; }
  $2 -c $d/$s.c -o $d/w.o 2>$d/we && clang -no-pie -o $d/w $d/w.o 2>>$d/we && $d/w > $d/w.txt || { echo "driver refuses $1 $s: $(head -c300 $d/we)"; cp $d/$s.c $here/m/refused_$5.c; continue; }
  paste -d'~' $d/ref.txt $d/w.txt | awk -F'~' -v s=$s '$1!=$2{print s" "$1"  GOT "$2}' >> $d/diff; wc -l < $d/ref.txt >> $d/n
done
echo "$5 $1: $(awk '{s+=$1} END{print s}' $d/n) checks, $(wc -l < $d/diff) wrong"; sed 's/^[0-9]* //; s/ |.*//; s/^[^ ]* \[/[/' $d/diff | sort | uniq -c | sort -rn | head -40; cp $d/diff $here/m/diff_$5_$1.txt; rm -r $d
