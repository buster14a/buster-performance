#!/usr/bin/env bash
# trace_variant.sh NAME UNIT CPU: a stepped compile by wf-cc-NAME, its table and its address ranges read from the binary.
set -euo pipefail
W=${W:-$PWD}
C=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
MH="-nostdinc -I$C/libc/musl/arch/x86_64 -I$C/libc/musl/arch/generic -I$C/musl-generated/obj/include -I$C/libc/musl/include"
MUSL="-w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 -I$C/libc/musl/arch/x86_64 -I$C/libc/musl/arch/generic -I$C/musl-generated/obj/src/internal -I$C/libc/musl/src/include -I$C/libc/musl/src/internal -I$C/musl-generated/obj/include -I$C/libc/musl/include -c"
args_sqlite3="-c -w $MH -I$C/sqlite -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION $C/sqlite/sqlite3.c"
args_shell="-c -w $MH -I$C/sqlite -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION $C/sqlite/shell.c"
args_vfprintf="$MUSL $C/libc/musl/src/stdio/vfprintf.c"
n=$1; u=$2; cpu=$3
v=args_$u
cd "$W"
b=wf-cc-$n
[ -f $b.tab ] || python3 tool/prep.py $b $b.tab $b.txt > /dev/null
sec() { readelf -SW $b | sed 's/\[ *[0-9]*\]//' | awk -v s="$1" '$1==s {print $3, $5}'; }
E=$(nm $b | awk '$3=="eng" {print $1}')
set -- $(sec .rodata); lo=$1; hi=$(printf '%x' $((0x$1 + 0x$2)))
set -- $(sec .data.rel.ro); rw=$1
set -- $(sec .bss); be=$(printf '%x' $((0x$1 + 0x$2)))
date -u +%FT%TZ
taskset -c "$cpu" ./step3 $b.tab out3_${n}_$u.bin $E 67500 $lo $hi $rw $be -- ./$b ${!v} -o /dev/shm/dm/${n}_$u.step.o
./wf-cc ${!v} -o /dev/shm/dm/${n}_$u.ref.o
cmp /dev/shm/dm/${n}_$u.step.o /dev/shm/dm/${n}_$u.ref.o && echo "$n $u same-object as the baseline's $(sha256sum < /dev/shm/dm/${n}_$u.step.o)"
date -u +%FT%TZ
echo "run exit 0"
