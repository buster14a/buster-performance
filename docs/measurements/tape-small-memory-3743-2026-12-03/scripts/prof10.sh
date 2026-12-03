#!/usr/bin/env bash
# census3: names, the tape's high-water count and the kept tokens' high-water, per unit (main's layout).
cd ~/buster-fast-bench/tape-claude-ky3spc
export EXCLUSIVE_OWNER=claude-tape-ky3spc EXCLUSIVE_TITLE="tape path compile speed" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3743
W=$PWD
C=$W/census/build/compiler
CORP=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
LUA=$W/lua-5.4.8
kit=$W/raddebugger-tape-5b0d5f6
source $kit/options.sh
musl=(--tape -c --predefines provenance/gnu17-pinned-predefines.txt --target=x86_64-linux-gnu -march=znver5 -w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 -I libc/musl/arch/x86_64 -I libc/musl/arch/generic -I musl-generated/obj/src/internal -I libc/musl/src/include -I libc/musl/src/internal -I musl-generated/obj/include -I libc/musl/include)
row() { # set name, unit name, then the command
  local set=$1 name=$2; shift 2
  BUSTER_TAPE_CENSUS=1 BUSTER_TAPE_IDENT_SPAN=1 "$@" -o /dev/shm/tcky10.o 2> /dev/shm/c10.txt > /dev/null
  local tape=$(readelf -p .comment /dev/shm/tcky10.o 2>/dev/null | grep -c 'buster tape')
  echo "$set $name $tape $(grep '^names' /dev/shm/c10.txt) $(awk '/^heap/ {print $3}' /dev/shm/c10.txt)"
}
all() {
cd $LUA/src
for f in *.c; do row lua ${f%.c} $C --tape -c -std=gnu17 -DLUA_USE_JUMPTABLE=1 $f; done
cd $CORP
for f in $(ls libc/musl/src/*/*.c | awk 'NR % 4 == 0'); do row musl $f $C "${musl[@]}" $f; done
cd $kit/raddebugger/build
for u in "${rad_units[@]}"; do row rad $(basename $u) $C "${rad_flags[@]}" ../src/$u.c; done
cd $CORP/sqlite
row sqlite sqlite3 $C --tape -c -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I. sqlite3.c
row sqlite shell $C --tape -c -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -I. shell.c
}
{
~/buster-fast-bench/exclusive.sh bash -c "$(declare -f row all); W=$W C=$C CORP=$CORP LUA=$LUA kit=$kit; $(declare -p musl rad_flags rad_units); all"
rm -f /dev/shm/tcky10.o /dev/shm/c10.txt
echo done
} > $W/prof10.log 2>&1
