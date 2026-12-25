#!/bin/bash
# run.sh BIN FIRST LAST COUNT: verdicts of the checker against what the programs do
S=/tmp/claude-0/s/784911910304/scratchpad; R=$S/t/reuse
one() { d=$(mktemp -d /dev/shm/reuse.XXXX); python3 $R/gen.py $1 $3 $d || exit 1
  O="-w -std=gnu17 -fno-strict-aliasing"; clang $O -O0 -c $d/a.c -o $d/a.o && clang $O -O1 -fno-optimize-sibling-calls -c $d/b.c -o $d/b.o && objcopy --prefix-symbols=A_ $d/a.o $d/a2.o && objcopy --prefix-symbols=B_ $d/b.o $d/b2.o || { echo "FAIL $1"; exit; }
  for w in A B; do R2=""; for s in ep es eo ew ea g0 g1 gp; do R2="$R2 --redefine-sym ${w}_$s=$s"; done; l=$(echo $w | tr AB ab); objcopy $R2 $d/${l}2.o || { echo "FAIL $1"; exit; }; done
  clang -w -O1 $d/m.c $d/a2.o $d/b2.o -o $d/m && $d/m > $d/out.txt || { echo "FAIL $1"; exit; }
  tail -1 $d/out.txt | grep -q "^done" || { echo "FAIL $1"; exit; }
  grep -v "^done" $d/out.txt | awk '{print $1}' | sort > $d/bad.txt
  OTHER=$d/b.c $S/bin/$2 --cc $S/t/ordfz/ours-cc --steps 60000 --all $d/a.c | awk -F'\t' '$3 ~ /^f[0-9]+$/ {print $3 "\t" $4}' | sort > $d/v.txt
  sed -n 's/^\/\* \(.*\) \*\/ u32 \(f[0-9]*\)(.*/\2\t\1/p' $d/b.c | sort > $d/k.txt
  join -t$'\t' $d/v.txt $d/k.txt | while IFS=$'\t' read f v k; do grep -qx "$f" $d/bad.txt && w=bad || w=ok; echo "$w	$v	${k%% *}	$1 $f"; done
  rm -rf $d; }
export -f one; export S R
seq $2 $3 | xargs -P 4 -I{} bash -c "one {} $1 $4"
