#!/bin/bash
# serun.sh OUT NAME=COMPILER...: segen.py's functions by clang at -O0, -O2 and under its undefined-behaviour
# sanitizer (the three outputs must be the same: OUT/clang.out), then by each COMPILER's -c --tape (the object must
# be the tape path's), linked with clang's build of se_main.c, each function run in a process of its own and
# compared with clang's lines (seeach.sh). OUT/NAME.txt gets a compiler's summary.
S=$(cd "$(dirname "$0")" && pwd); O=$(mkdir -p "$1" && cd "$1" && pwd); shift
cd "$O" || exit 1
python3 "$S/segen.py" se.c && cp "$S/se_main.c" "$S/seeach.sh" . || exit 1
echo "$(grep -c '^static long f[0-9]' se.c) functions"
i=0
for o in "-O0" "-O2" "-O1 -fsanitize=undefined -fno-sanitize-recover=undefined"; do
  i=$((i + 1)); clang $o -w -std=gnu11 se.c se_main.c -o se-clang-$i && ./se-clang-$i > clang-$i.out || { echo "clang $o FAILED"; exit 1; }
done
cmp -s clang-1.out clang-2.out && cmp -s clang-1.out clang-3.out || { echo "clang's three outputs differ"; exit 1; }
mv clang-1.out clang.out; rm -f clang-2.out clang-3.out
echo "clang at -O0, at -O2 and under its sanitizer: the same $(wc -l < clang.out) lines"
for pair in "$@"; do
  n=${pair%%=*}; c=${pair#*=}
  "$c" --tape -std=gnu11 -c se.c -o se-$n.o 2> se-$n.err || { echo "$n: compile FAILED"; continue; }
  w=$(readelf -p .comment se-$n.o | grep -o 'buster[a-z ]*' | head -1)
  clang -w se-$n.o se_main.c -o se-$n || { echo "$n: link FAILED"; continue; }
  { echo "$n: the object written by '$w'"; ./seeach.sh ./se-$n clang.out; } | tee $n.txt
done
