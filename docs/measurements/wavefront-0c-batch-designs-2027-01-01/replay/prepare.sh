#!/usr/bin/env bash
# ./prepare.sh BUSTER-WF BUSTER-CC IN.i OUTDIR [K]: makes every input of the replay experiment from one preprocessed unit, and checks them.
# K is 5 unless the unit is too large for it. Needs llvm-nm and python3. Untimed: run it on the machine that measures, but under its lock
# only if it must be (it compiles eight times).
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
wf=$(realpath "$1"); cc=$(realpath "$2"); in=$(realpath "$3"); out=$4; k=${5:-5}
mkdir -p "$out/groups"; out=$(realpath "$out"); cd "$out"
cp "$in" alone.c
"$cc" -w -c alone.c -o alone.o
llvm-nm --defined-only alone.o | awk '$2 ~ /[tT]/ { print $3 }' > names.txt
python3 "$here/groups.py" "$in" names.txt groups
make() { python3 "$here/copies.py" "$in" "$@" 2>/dev/null; } # OUT K J GROUP NAMES
all=1000000
for j in $(seq 0 "$k"); do make "near_$j.c" "$k" "$j" 1 names.txt; done
for g in 8 64; do for j in 0 1; do make "at${g}_$j.c" 1 "$j" "$g" names.txt; done; done
for j in 0 1; do make "far_$j.c" 1 "$j" $all names.txt; EMPTY=1 make "emptyfar_$j.c" 1 "$j" $all names.txt; done
for j in $((k - 1)) "$k"; do EMPTY=1 make "emptynear_$j.c" "$k" "$j" 1 names.txt; done
while IFS=$'\t' read -r g _; do
    make "far_$g.c" 1 1 $all "groups/$g.txt"
    for j in $((k - 1)) "$k"; do make "near_${g}_$j.c" "$k" "$j" 1 "groups/$g.txt"; done
done < groups/groups.tsv
echo "$k" > k
for f in near_0 far_0 at8_0; do
    "$cc" -w -c "$f.c" -o check.o; cmp check.o alone.o || { echo "prepare.sh: $f isn't the original's object" >&2; exit 1; }
done
for f in near_"$k" far_1; do "$cc" -w -c "$f.c" -o check.o; python3 "$here/same.py" check.o; done
rm -f check.o; ls ./*.c | wc -l | sed 's/$/ inputs/'; "$wf" --bench-warm 1 near_"$k".c /dev/null 2>&1 | head -1
