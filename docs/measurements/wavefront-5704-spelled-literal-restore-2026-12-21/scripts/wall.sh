#!/usr/bin/env bash
# wall.sh CORPUS REPS BASE HEAD: wf_bench --pair wall time of two drivers (fresh tmpfs copies) on cold compiles. One lock hold.
set -euo pipefail
DIR=~/buster-fast-bench/5704-claude
OUT=/dev/shm/5704-claude; rm -rf "$OUT"; mkdir -p "$OUT/bin" "$DIR/res"
source "$DIR/corp.sh"; args_for "$1"
cp "$DIR/cc-$3" "$OUT/bin/cc-$3"; cp "$DIR/cc-$4" "$OUT/bin/cc-$4"
A=("${ARGS[@]}"); B=("${ARGS[@]}")
A[${#A[@]}-1]="$OUT/a.o"; B[${#B[@]}-1]="$OUT/b.o"
cat /proc/loadavg > "$DIR/res/$1.$3-$4.wall.txt"
"$DIR/wf_bench" --reps "$2" --raw "$DIR/res/$1.$3-$4.wall.raw" --pair -- "$3" "$OUT/bin/cc-$3" "${A[@]}" ::: "$4" "$OUT/bin/cc-$4" "${B[@]}" >> "$DIR/res/$1.$3-$4.wall.txt" 2>&1
cmp "$OUT/a.o" "$OUT/b.o" && echo "objects identical" >> "$DIR/res/$1.$3-$4.wall.txt"
tail -12 "$DIR/res/$1.$3-$4.wall.txt"
rm -rf "$OUT"
