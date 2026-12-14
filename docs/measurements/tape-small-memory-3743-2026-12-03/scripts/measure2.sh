#!/usr/bin/env bash
# measure2.sh A B OUT (measure.sh with each run's elapsed time): A's and B's eight placements (shifts-A, shifts-B) over five sets, each set's runs A B B A at each
# placement, one perf stat of a set's whole run each, pinned to CPU 2, each run its own hold of the lock.
set -uo pipefail
cd ~/buster-fast-bench/tape-claude-ky3spc
export EXCLUSIVE_OWNER=claude-tape-ky3spc EXCLUSIVE_TITLE="tape path compile speed" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3743
W=$PWD; A=$1; B=$2; OUT=$W/$3
mkdir -p $OUT
CORP=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
LUA=$W/lua-5.4.8
kit=$W/raddebugger-tape-5b0d5f6
source $kit/options.sh
musl=(--tape -c --predefines provenance/gnu17-pinned-predefines.txt --target=x86_64-linux-gnu -march=znver5 -w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 -I libc/musl/arch/x86_64 -I libc/musl/arch/generic -I musl-generated/obj/src/internal -I libc/musl/src/include -I libc/musl/src/internal -I musl-generated/obj/include -I libc/musl/include)
o=(-o /dev/shm/tcky-measure.o)
line() { local dir=$1; shift; local IFS=$'\t'; echo "$dir"$'\t'"$*"; }
[ -x runset2 ] || gcc -O2 -o runset2 runset2.c
{
  line $CORP "${musl[@]}" $W/prof1/empty.c "${o[@]}"
} > $OUT/list-empty.txt
(cd $CORP && for f in $(ls libc/musl/src/*/*.c | awk 'NR % 4 == 0'); do line $CORP "${musl[@]}" $f "${o[@]}"; done) > $OUT/list-musl.txt
(cd $LUA/src && for f in *.c; do line $LUA/src --tape -c -std=gnu17 -DLUA_USE_JUMPTABLE=1 $f "${o[@]}"; done) > $OUT/list-lua.txt
for u in "${rad_units[@]}"; do line $kit/raddebugger/build "${rad_flags[@]}" ../src/$u.c "${o[@]}"; done > $OUT/list-rad.txt
line $CORP/sqlite --tape -c -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I. sqlite3.c "${o[@]}" > $OUT/list-sqlite.txt
declare -A rounds=([empty]=300 [musl]=3 [lua]=3 [rad]=2 [sqlite]=20)
sets=(empty musl lua rad sqlite)
# Each executable once over every set first: the files in the page cache, the executables' pages read.
for b in $A $B; do for s in "${sets[@]}"; do ./runset2 $OUT/list-$s.txt $W/shifts-$b/compiler-0 1 || echo "warm-up $b $s failed"; done; done
one() { # build placement set
  local b=$1 p=$2 s=$3
  ~/buster-fast-bench/exclusive.sh perf stat -x, -e cycles:u,cycles:k,instructions:u -o $OUT/$s-$p-$b.$4.stat taskset -c 2 ./runset2 $OUT/list-$s.txt $W/shifts-$b/compiler-$p ${rounds[$s]} 2> $OUT/$s-$p-$b.$4.time || echo "run $b $p $s failed"
}
for p in 0 528 1056 1584 2112 2640 3168 3696; do
  for s in "${sets[@]}"; do
    one $A $p $s 1; one $B $p $s 1; one $B $p $s 2; one $A $p $s 2
  done
  echo "placement $p done"
done
rm -f /dev/shm/tcky-measure.o
echo done
