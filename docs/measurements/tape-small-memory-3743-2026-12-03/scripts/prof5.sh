#!/usr/bin/env bash
# The census build: resident pages of each arena span per unit (front heap huge and not), and counts with the
# front heap's huge page and without (the same binary, an environment variable apart).
cd ~/buster-fast-bench/tape-claude-ky3spc
export EXCLUSIVE_OWNER=claude-tape-ky3spc EXCLUSIVE_TITLE="tape path compile speed" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3743
W=$PWD
C=$W/census/build/compiler
CORP=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
LUA=$W/lua-5.4.8
kit=$W/raddebugger-tape-5b0d5f6
source $kit/options.sh
mkdir -p prof5
musl=(--tape -c --predefines provenance/gnu17-pinned-predefines.txt --target=x86_64-linux-gnu -march=znver5 -w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 -I libc/musl/arch/x86_64 -I libc/musl/arch/generic -I musl-generated/obj/src/internal -I libc/musl/src/include -I libc/musl/src/internal -I musl-generated/obj/include -I libc/musl/include)
ev=cycles:u,cycles:k,instructions:u,page-faults,task-clock
census() { # name, then the command
  local name=$1; shift
  BUSTER_TAPE_CENSUS=1 "$@" -o /dev/shm/tcky.o 2> $W/prof5/$name-census.txt > /dev/null
  BUSTER_TAPE_CENSUS=1 BUSTER_TAPE_NO_FRONT_HUGE=1 "$@" -o /dev/shm/tcky.o 2> $W/prof5/$name-census-nohuge.txt > /dev/null
  printf '%-16s %s | nohuge %s %s\n' "$name" "$(tail -1 $W/prof5/$name-census.txt)" "$(tail -1 $W/prof5/$name-census-nohuge.txt)" "$(readelf -p .comment /dev/shm/tcky.o | grep -o 'buster.*')"
}
stat() { # name, repeats, then the command
  local name=$1 reps=$2; shift 2
  ~/buster-fast-bench/exclusive.sh taskset -c 2 perf stat -r $reps -e $ev -x, -o $W/prof5/$name.stat "$@" -o /dev/shm/tcky.o > /dev/null 2>&1
  ~/buster-fast-bench/exclusive.sh env BUSTER_TAPE_NO_FRONT_HUGE=1 taskset -c 2 perf stat -r $reps -e $ev -x, -o $W/prof5/$name-nohuge.stat "$@" -o /dev/shm/tcky.o > /dev/null 2>&1
  printf '%-16s huge   %s\n' "$name" "$(grep -v '^#' $W/prof5/$name.stat | awk -F, 'NF > 3 {printf "%s=%s ", $3, $1}')"
  printf '%-16s nohuge %s\n' "$name" "$(grep -v '^#' $W/prof5/$name-nohuge.stat | awk -F, 'NF > 3 {printf "%s=%s ", $3, $1}')"
}
{
cd $CORP
census empty $C "${musl[@]}" $W/prof1/empty.c
census printf $C "${musl[@]}" libc/musl/src/stdio/printf.c
census strlen $C "${musl[@]}" libc/musl/src/string/strlen.c
census qsort $C "${musl[@]}" libc/musl/src/stdlib/qsort.c
cd $LUA/src
census lapi $C --tape -c -std=gnu17 -DLUA_USE_JUMPTABLE=1 lapi.c
census lvm $C --tape -c -std=gnu17 -DLUA_USE_JUMPTABLE=1 lvm.c
cd $kit/raddebugger/build
census metagen $C "${rad_flags[@]}" ../src/metagen/metagen_main.c
census raddbg $C "${rad_flags[@]}" ../src/raddbg/raddbg_main.c
cd $CORP/sqlite
census sqlite $C --tape -c -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I. sqlite3.c
# callers
grep -h -o 'caller=0x[0-9a-f]*' $W/prof5/*-census*.txt | sort -u | sed 's/caller=//' > $W/prof5/callers.txt
addr2line -f -s -e $C $(cat $W/prof5/callers.txt) | paste - - > $W/prof5/callers-resolved.txt
paste $W/prof5/callers.txt $W/prof5/callers-resolved.txt > $W/prof5/callers-map.txt
cd $CORP
stat empty 200 $C "${musl[@]}" $W/prof1/empty.c
stat printf 200 $C "${musl[@]}" libc/musl/src/stdio/printf.c
stat strlen 200 $C "${musl[@]}" libc/musl/src/string/strlen.c
cd $LUA/src
stat lapi 50 $C --tape -c -std=gnu17 -DLUA_USE_JUMPTABLE=1 lapi.c
cd $kit/raddebugger/build
stat metagen 20 $C "${rad_flags[@]}" ../src/metagen/metagen_main.c
rm -f /dev/shm/tcky.o
echo done
} > $W/prof5.log 2>&1
