#!/bin/bash
# exrun.sh SEED COUNT COMPILER [OUT] (GEN=exgen2.py and FEATURES=a,b in the environment pick the generator and what
# it uses): the generator's functions for SEED by clang -fwrapv at -O0, at -O2 and under its
# sanitizers (functions on which the three disagree are the generator's own and are set aside), then by COMPILER
# -c --tape -fwrapv, each function in a process of its own against clang's lines. Prints the functions that differ.
S=$(cd "$(dirname "$0")" && pwd); seed=$1; count=$2; comp=$3; O=${4:-/tmp/claude-0/exrun/$seed}
mkdir -p "$O" && cd "$O" || exit 1
python3 "$S/${GEN:-exgen.py}" "$seed" "$count" ex.c ${FEATURES:+"$FEATURES"} && cp "$S/ex_main.c" . || exit 1
clang -O0 -fwrapv -w -std=gnu11 ex.c ex_main.c -o ex-O0 2> clang.err || { echo "seed $seed: clang FAILED: $(grep -m1 error clang.err | cut -c1-200)"; exit 1; }
clang -O2 -fwrapv -w -std=gnu11 ex.c ex_main.c -o ex-O2 2>> clang.err || exit 1
clang -O1 -fwrapv -fsanitize=undefined,address,float-cast-overflow,bounds -fno-sanitize-recover=all -w -std=gnu11 ex.c ex_main.c -o ex-ub 2>> clang.err || exit 1
rm -f bails.txt
BUSTER_TEST_TAPE_BAILS=$O/bails.txt "$comp" --tape -fwrapv -std=gnu11 -c ex.c -o ex-tape.o 2> tape.err || { echo "seed $seed: the compiler FAILED: $(head -2 tape.err | cut -c1-300)"; exit 1; }
w=$(readelf -p .comment ex-tape.o | grep -o 'buster[a-z ]*' | head -1)
[ "$w" = "buster tape" ] || { echo "seed $seed: the object is by '$w': $(cut -c1-200 bails.txt 2>/dev/null | head -1)"; exit 2; }
clang -w ex-tape.o ex_main.c -o ex-tape || { echo "seed $seed: link FAILED"; exit 1; }
bad=0; skipped=0; : > differ.txt
for ((f = 1; f <= count; f += 1)); do
  a=$(timeout 20 ./ex-O0 $f 2>/dev/null); b=$(timeout 20 ./ex-O2 $f 2>/dev/null); c=$(timeout 20 ./ex-ub $f 2>/dev/null)
  if [ "$a" != "$b" ] || [ "$a" != "$c" ]; then skipped=$((skipped + 1)); continue; fi
  t=$(timeout 20 ./ex-tape $f 2>/dev/null)
  if [ "$t" != "$a" ]; then bad=$((bad + 1)); echo "f$f" >> differ.txt; fi
done
echo "seed $seed: $count functions, $skipped set aside (clang's three builds disagree), $bad differ by the tape path: $(tr '\n' ' ' < differ.txt | cut -c1-200)"
