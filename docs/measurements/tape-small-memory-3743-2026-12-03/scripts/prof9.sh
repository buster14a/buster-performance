#!/usr/bin/env bash
# census2 over many units: the heap's used kilobytes and huge pages touched, with the identifier table's first slots
# in a span of their own (as main) and in the heap.
cd ~/buster-fast-bench/tape-claude-ky3spc
W=$PWD
C=$W/census/build/compiler
CORP=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
LUA=$W/lua-5.4.8
musl=(--tape -c --predefines provenance/gnu17-pinned-predefines.txt --target=x86_64-linux-gnu -march=znver5 -w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 -I libc/musl/arch/x86_64 -I libc/musl/arch/generic -I musl-generated/obj/src/internal -I libc/musl/src/include -I libc/musl/src/internal -I musl-generated/obj/include -I libc/musl/include)
row() { # set name, unit name, then the command
  local set=$1 name=$2; shift 2
  BUSTER_TAPE_CENSUS=1 BUSTER_TAPE_IDENT_SPAN=1 "$@" -o /dev/shm/tcky9.o 2> /dev/shm/c9a.txt > /dev/null
  local ok=$?
  local tape=$(readelf -p .comment /dev/shm/tcky9.o 2>/dev/null | grep -c 'buster tape')
  BUSTER_TAPE_CENSUS=1 "$@" -o /dev/shm/tcky9.o 2> /dev/shm/c9b.txt > /dev/null
  local a=$(awk '/^heap/ {u=$3; sub("used=","",u); n=0; for (i=6;i<=NF;i++) if ($i>0) n++; print u, n}' /dev/shm/c9a.txt)
  local b=$(awk '/^heap/ {u=$3; sub("used=","",u); n=0; for (i=6;i<=NF;i++) if ($i>0) n++; print u, n}' /dev/shm/c9b.txt)
  echo "$set $name $ok $tape $a $b"
}
{
cd $LUA/src
for f in *.c; do row lua ${f%.c} $C --tape -c -std=gnu17 -DLUA_USE_JUMPTABLE=1 $f; done
cd $CORP
for f in $(ls libc/musl/src/{string,stdio,stdlib,math,time,unistd,network,thread,misc,locale}/*.c 2>/dev/null | awk 'NR % 3 == 0'); do row musl $f $C "${musl[@]}" $f; done
rm -f /dev/shm/tcky9.o /dev/shm/c9a.txt /dev/shm/c9b.txt
echo done
} > $W/prof9.log 2>&1
