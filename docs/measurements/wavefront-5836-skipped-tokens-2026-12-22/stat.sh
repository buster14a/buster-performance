#!/bin/bash
# stat.sh ROUNDS ARMS... : interleaved perf stat of each arm on each workload
cd ~/buster-fast-bench/5836-claude; R=$1; shift
D=$PWD; I=$D/inputs/corpus; H="-nostdinc -isystem $I/headers/usr/lib/clang/23/include -isystem $I/headers/usr/include"
L=$(sed "s#^.*/inputs/#$D/inputs/#" ../5723-opencode-deepseek/inputs/lua33.list | tr '\n' ' ')
Mu=$(sed "s#^.*/inputs/#$D/inputs/#" ../5723-opencode-deepseek/inputs/musl1336.list | tr '\n' ' ')
m=$I/libc/musl; Mi="-I$m/arch/x86_64 -I$I/musl-generated/obj/src/internal -I$I/musl-generated/obj/include -I$m/arch/generic -I$m/src/include -I$m/src/internal -I$m/include"
printf '#include <stdio.h>\nint main(void) { puts("hello"); return 0; }\n' > hello.c
mkdir -p /dev/shm/5836/{l,m}; O=/dev/shm/5836
run(){ # arm load
 b=$D/bin/$1; case $2 in
 sqlite) c="$b -DSQLITE_THREADSAFE=0 -w $H -c $I/sqlite/sqlite3.c -o $O/s.o"; w=$O;;
 shell) c="$b -w $H -I$I/sqlite -c $I/sqlite/shell.c -o $O/sh.o"; w=$O;;
 lua) c="$b -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -w $H -c $L"; w=$O/l;;
 musl) c="$b -w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 $Mi -c $Mu"; w=$O/m;;
 hello) c="$b -w $H -c $D/hello.c -o $O/h.o"; w=$O;; esac
 cd $w; perf stat -x, -r ${3:-3} -e instructions:u,branch-misses:u,cycles:u,branches:u taskset -c 2 $c 2>$O/st >/dev/null || { echo "$1 $2 FAILED"; cat $O/st | head -3; }
 awk -F, -v a=$1 -v l=$2 '/instructions/{i=$1}/branch-misses/{m=$1}/cycles/{c=$1}/branches/{b=$1}END{print l,a,i,m,c,b}' $O/st; cd $D; }
for r in $(seq $R); do for l in sqlite shell lua musl hello; do for a in "$@"; do run $a $l; done; done; done
