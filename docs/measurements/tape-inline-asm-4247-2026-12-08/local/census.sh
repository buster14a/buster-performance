#!/bin/bash
# census.sh VERDICTS OUT : for each "leaves" file, its first bail reason where the default -c is silent.
cd /home/user/buster
C=/home/user/buster/build/corpus
H=(--predefines $C/provenance/gnu17-pinned-predefines.txt --target=x86_64-linux-gnu -march=znver5 -std=gnu17 -nostdinc -isystem $C/headers/usr/lib/clang/23/include -isystem $C/headers/usr/local/include -isystem $C/headers/usr/include)
T=$(mktemp -d)
one() {
  f=$1; b=$T/$(echo "$f" | tr / _).bails
  out=$(cd $T && BUSTER_TEST_TAPE_BAILS=$b /home/user/buster/build/compiler -c /home/user/buster/$f -o $T/$(basename $f).o "${H[@]}" 2>&1); st=$?
  if [ $st -eq 0 ] && [ -z "$out" ]; then printf '%s\t%s\n' "$f" "$(head -1 $b 2>/dev/null)"; fi
}
export -f one; export T; export H_STR
grep -P '^leaves\tby default' "$1" | cut -f3 > $T/list
while read f; do one "$f"; done < $T/list > "$2"
rm -rf $T
