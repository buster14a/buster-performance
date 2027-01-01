#!/usr/bin/env bash
# ./prepare.sh BUSTER-WF BUSTER-CC IN.i OUTDIR [K [PART]]: makes every input of the replay experiment from one preprocessed unit, and checks them.
# K is 5. With PART = 3 only every third function is repeated. The compiler keeps 4 M tokens of unused functions and lowers what is beyond, so
# K times the tokens of the repeated functions has to stay below that: the check of near_0 fails otherwise. Needs llvm-nm and python3. Untimed: run it on the machine that measures, but under its lock
# only if it must be (it compiles seven times).
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
wf=$(realpath "$1"); cc=$(realpath "$2"); in=$(realpath "$3"); out=$4; k=${5:-5}; part=${6:-1}
mkdir -p "$out/groups"; out=$(realpath "$out"); cd "$out"
cp "$in" alone.c
"$cc" -w -c alone.c -o alone.o
llvm-nm --defined-only alone.o | awk '$2 ~ /[tT]/ { print $3 }' > names.txt
if [ "$part" -gt 1 ]; then mv names.txt all.txt; awk -v p="$part" 'NR % p == 0' all.txt > names.txt; else rm -f all.txt; fi
python3 "$here/groups.py" "$in" names.txt groups
python3 "$here/arms.py" "$in" "$k"
echo "$k" > k
for f in near_0 far_0 at8_0; do
    "$cc" -w -c "$f.c" -o check.o; cmp -s check.o alone.o || python3 "$here/same.py" check.o alone.o || { echo "prepare.sh: $f doesn't have the original's functions" >&2; exit 1; }
done
for f in near_"$k" far_1; do "$cc" -w -c "$f.c" -o check.o; python3 "$here/same.py" check.o; done
rm -f check.o; ls ./*.c | wc -l | sed 's/$/ inputs/'; "$wf" --bench-warm 1 near_"$k".c /dev/null 2>&1 | head -1
