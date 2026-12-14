#!/usr/bin/env bash
# A/B of two builds on a few units: perf stat counts, interleaved (A B B A), each run its own hold of the lock.
# Usage: ab1.sh A B OUT
cd ~/buster-fast-bench/tape-claude-ky3spc
export EXCLUSIVE_OWNER=claude-tape-ky3spc EXCLUSIVE_TITLE="tape path compile speed" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3743
W=$PWD
A=$1; B=$2; OUT=$W/$3
mkdir -p $OUT
CORP=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
LUA=$W/lua-5.4.8
kit=$W/raddebugger-tape-5b0d5f6
source $kit/options.sh
musl=(--tape -c --predefines provenance/gnu17-pinned-predefines.txt --target=x86_64-linux-gnu -march=znver5 -w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 -I libc/musl/arch/x86_64 -I libc/musl/arch/generic -I musl-generated/obj/src/internal -I libc/musl/src/include -I libc/musl/src/internal -I musl-generated/obj/include -I libc/musl/include)
ev=cycles:u,cycles:k,instructions:u,page-faults
one() { # build name reps, then args
  local b=$1 name=$2 reps=$3; shift 3
  ~/buster-fast-bench/exclusive.sh taskset -c 2 perf stat -r $reps -e $ev -x, -o $OUT/$name-$b.stat $W/$b/build/compiler "$@" -o /dev/shm/tcky-$b.o > /dev/null 2>&1
  grep -v '^#' $OUT/$name-$b.stat | awk -F, -v n=$name -v b=$b 'NF > 3 {v[$3]=$1} END {printf "%-10s %-6s u=%9d k=%9d sum=%9d ins=%10d faults=%d\n", n, b, v["cycles:u"], v["cycles:k"], v["cycles:u"]+v["cycles:k"], v["instructions:u"], v["page-faults"]}'
}
pair() { # name reps, then args
  local name=$1 reps=$2; shift 2
  one $A $name $reps "$@"; one $B $name $reps "$@"; one $B $name $reps "$@"; one $A $name $reps "$@"
  cmp -s /dev/shm/tcky-$A.o /dev/shm/tcky-$B.o && echo "$name same object" || echo "$name OBJECTS DIFFER"
}
{
cd $CORP
pair empty 300 "${musl[@]}" $W/prof1/empty.c
pair printf 300 "${musl[@]}" libc/musl/src/stdio/printf.c
pair strlen 300 "${musl[@]}" libc/musl/src/string/strlen.c
pair qsort 200 "${musl[@]}" libc/musl/src/stdlib/qsort.c
cd $LUA/src
pair lapi 60 --tape -c -std=gnu17 -DLUA_USE_JUMPTABLE=1 lapi.c
pair lvm 60 --tape -c -std=gnu17 -DLUA_USE_JUMPTABLE=1 lvm.c
cd $kit/raddebugger/build
pair metagen 15 "${rad_flags[@]}" ../src/metagen/metagen_main.c
cd $CORP/sqlite
pair sqlite 10 --tape -c -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I. sqlite3.c
rm -f /dev/shm/tcky-$A.o /dev/shm/tcky-$B.o
echo done
} > $OUT.log 2>&1
