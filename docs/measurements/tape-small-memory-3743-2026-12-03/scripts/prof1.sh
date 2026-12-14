#!/usr/bin/env bash
# First look: whole-process counts of main's tape path on small and large units, a trivial static program's exec floor,
# and the syscalls of a small musl unit. Each perf run is its own hold of the lock.
cd ~/buster-fast-bench/tape-claude-ky3spc
export EXCLUSIVE_OWNER=claude-tape-ky3spc EXCLUSIVE_TITLE="tape path compile speed" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3743
W=$PWD
C=$W/main/build/compiler
CORP=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
LUA=$W/lua-5.4.8
[ -d "$LUA" ] || cp -r ~/buster-fast-bench/3309-claude/inputs/lua-5.4.8 "$LUA"
mkdir -p prof1
printf 'int main(void){return 0;}\n' > prof1/nothing.c
clang -O2 -static -o prof1/nothing prof1/nothing.c
printf 'int tape_unit_marker;\n' > prof1/empty.c
musl=(--tape -c --predefines provenance/gnu17-pinned-predefines.txt --target=x86_64-linux-gnu -march=znver5 -w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 -I libc/musl/arch/x86_64 -I libc/musl/arch/generic -I musl-generated/obj/src/internal -I libc/musl/src/include -I libc/musl/src/internal -I musl-generated/obj/include -I libc/musl/include)
ev=cycles:u,cycles:k,instructions:u,page-faults,task-clock
stat() { # name, then the command
  local name=$1; shift
  ~/buster-fast-bench/exclusive.sh taskset -c 2 perf stat -r 40 -e $ev -x, -o $W/prof1/$name.stat "$@" > /dev/null 2>&1
  printf '%-22s %s\n' "$name" "$(grep -v '^#' $W/prof1/$name.stat | awk -F, 'NF > 3 {printf "%s=%s ", $3, $1}')"
}
{
cd $CORP
stat nothing $W/prof1/nothing
stat empty-musl $C "${musl[@]}" $W/prof1/empty.c -o /dev/shm/tcky.o
for f in string/memcpy stdio/printf string/strlen math/sin aio/aio stdlib/qsort; do
  stat "musl-$(basename $f)" $C "${musl[@]}" libc/musl/src/$f.c -o /dev/shm/tcky.o
done
cd $LUA/src
for f in lvm lapi lstring; do
  stat "lua-$f" $C --tape -c -std=gnu17 -DLUA_USE_JUMPTABLE=1 $f.c -o /dev/shm/tcky.o
done
cd $CORP/sqlite
stat sqlite3 $C --tape -c -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I. sqlite3.c -o /dev/shm/tcky.o
readelf -p .comment /dev/shm/tcky.o | grep -o 'buster.*'
cd $CORP
strace -f -c -o $W/prof1/strace-printf.txt $C "${musl[@]}" libc/musl/src/stdio/printf.c -o /dev/shm/tcky.o
strace -f -tt -T -o $W/prof1/strace-printf-full.txt $C "${musl[@]}" libc/musl/src/stdio/printf.c -o /dev/shm/tcky.o
readelf -p .comment /dev/shm/tcky.o | grep -o 'buster.*'
rm -f /dev/shm/tcky.o
echo done
} > $W/prof1.log 2>&1
