#!/usr/bin/env bash
# census2: the front heap's resident pages per 2 MB region, the identifier table's first slots in the heap or in a
# span of their own (BUSTER_TAPE_IDENT_SPAN), the heap of huge pages or not (BUSTER_TAPE_NO_FRONT_HUGE).
cd ~/buster-fast-bench/tape-claude-ky3spc
W=$PWD
C=$W/census/build/compiler
CORP=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
LUA=$W/lua-5.4.8
kit=$W/raddebugger-tape-5b0d5f6
source $kit/options.sh
musl=(--tape -c --predefines provenance/gnu17-pinned-predefines.txt --target=x86_64-linux-gnu -march=znver5 -w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 -I libc/musl/arch/x86_64 -I libc/musl/arch/generic -I musl-generated/obj/src/internal -I libc/musl/src/include -I libc/musl/src/internal -I musl-generated/obj/include -I libc/musl/include)
census() { # name, then the command
  local name=$1; shift
  for mode in "heap huge" "span huge" "heap nohuge" "span nohuge"; do
    set -- "$@"
    local e=(BUSTER_TAPE_CENSUS=1)
    case "$mode" in span*) e+=(BUSTER_TAPE_IDENT_SPAN=1);; esac
    case "$mode" in *nohuge) e+=(BUSTER_TAPE_NO_FRONT_HUGE=1);; esac
    env "${e[@]}" "$@" -o /dev/shm/tcky.o 2> /dev/shm/census.txt > /dev/null
    printf '%-8s %-12s %s | %s\n' "$name" "$mode" "$(grep '^census total' /dev/shm/census.txt | sed 's/census total //')" "$(grep '^heap' /dev/shm/census.txt)"
  done
}
{
cd $CORP
census empty $C "${musl[@]}" $W/prof1/empty.c
census printf $C "${musl[@]}" libc/musl/src/stdio/printf.c
census qsort $C "${musl[@]}" libc/musl/src/stdlib/qsort.c
census aio $C "${musl[@]}" libc/musl/src/aio/aio.c
cd $LUA/src
for f in lapi lvm lcode lstrlib lua; do census $f $C --tape -c -std=gnu17 -DLUA_USE_JUMPTABLE=1 $f.c; done
cd $kit/raddebugger/build
census metagen $C "${rad_flags[@]}" ../src/metagen/metagen_main.c
census raddbg $C "${rad_flags[@]}" ../src/raddbg/raddbg_main.c
cd $CORP/sqlite
census sqlite $C --tape -c -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I. sqlite3.c
rm -f /dev/shm/tcky.o /dev/shm/census.txt
echo done
} > $W/prof8.log 2>&1
