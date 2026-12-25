#!/bin/bash
# rec4.sh ARMDIR CORPUS REPS ARM...: mispredicts, cycles and instruction cache misses by function of the arms at four pads, one corpus a hold.
# The compile loop is a file: musl's 1,336 paths don't fit in one argument of 128 KiB.
D=$1; u=$2; N=$3; shift 3; ARMS="$*"; T=$(ls -d ~/buster-fast-bench/claude-6202-t1-sweep-* | head -1); O=~/buster-fast-bench/claude-6202-ctr/rec-$u-${ARMS// /-}; rm -rf $O; mkdir -p $O /dev/shm/ctr6202-$u; cp $D/* /dev/shm/ctr6202-$u/; cd /dev/shm/ctr6202-$u
K=$T/wavefront-inputs/corpus; L=$T/wavefront-inputs/lua/src
if [ $u = lua33 ]; then F="-std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX"; ls $L/*.c | grep -v /luac.c > list
elif [ $u = sqlite3 ]; then F="-DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION -I$K/sqlite"; ls $K/sqlite/sqlite3.c > list
else F="-std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 -I$K/libc/musl/arch/x86_64 -I$K/libc/musl/arch/generic -I$K/musl-generated/obj/src/internal -I$K/libc/musl/src/include -I$K/libc/musl/src/internal -I$K/musl-generated/obj/include -I$K/libc/musl/include"; { ls $K/libc/musl/src/*/x86_64/*.c; ls $K/libc/musl/src/*/*.c; } | awk -F/ '!s[$NF]++' > list; fi
printf 'b=$1; n=$2; mapfile -t f < list; for ((i=0;i<n;i++)); do ./$b -w -c %s "${f[@]}"; done\n' "$F" > loop.sh
rm -f *.o; bash loop.sh ${ARMS%% *}-p0 1 2>> $O/err; n=$(ls *.o | wc -l); w=$(wc -l < list); echo "$u: $n objects of $w sources" | tee $O/coverage; [ "$n" = "$w" ] || exit 1
for e in ex_ret_brn_misp:u=701 cycles:u=50021 ic_tag_hit_miss.instruction_cache_miss:u=5003; do for p in 0 528 1056 1584; do for a in $ARMS; do
  taskset -c 2 perf record -q -B -o r.data -e ${e%%=*} -c ${e##*=} bash loop.sh $a-p$p $N 2>> $O/err
  perf report --stdio -n -i r.data --sort comm,sym -g none 2>> $O/err | grep -v "^#\|^$" > $O/$u.${e%%:*}.$a.p$p.txt
  [ $p = 0 ] && perf script -i r.data -F ip,sym 2>> $O/err | awk '{c[$1" "$2]++} END{for(k in c)print c[k],k}' | sort -rn | gzip > $O/ip.$u.${e%%:*}.$a.gz
done; done; done
cd; rm -rf /dev/shm/ctr6202-$u; sort $O/err | uniq -c | sort -rn | head -5 | cut -c1-200; ls $O | wc -l; du -sh $O
