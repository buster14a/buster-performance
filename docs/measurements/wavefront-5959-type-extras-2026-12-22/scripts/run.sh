#!/bin/bash
# run.sh "DRIVER [OPTION...]" "SEEDS" N: gen.py's files built by the driver and by clang, compared line by line; prints the
# number of checks, of wrong ones and of wrong ones by context, and leaves them in diff.txt.
here=$(cd "$(dirname "$0")" && pwd); d=$(mktemp -d); : > "$d/diff"
for s in $2; do
    python3 "$here/gen.py" "$s" "$3" > "$d/$s.c"
    clang -w -O0 -o "$d/ref" "$d/$s.c" && "$d/ref" > "$d/ref.txt" || { echo "clang refuses seed $s"; continue; }
    $1 -c "$d/$s.c" -o "$d/w.o" && clang -no-pie -o "$d/w" "$d/w.o" && "$d/w" > "$d/w.txt" || { echo "the driver refuses seed $s"; continue; }
    paste -d'~' "$d/ref.txt" "$d/w.txt" | awk -F'~' -v s="$s" '$1!=$2{print s" "$1"  GOT "$2}' >> "$d/diff"
    wc -l < "$d/ref.txt" >> "$d/n"
done
awk '{s+=$1} END{print s" checks"}' "$d/n"; echo "$(wc -l < "$d/diff") wrong"; awk '{print $2}' "$d/diff" | sort | uniq -c | sort -rn
cp "$d/diff" diff.txt; rm -r "$d"
