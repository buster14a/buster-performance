#!/bin/bash
# ab.sh CORPUS: base and head at four .text placements, 31 rounds, then user instructions of each (buster#5861)
D=$HOME/buster-fast-bench/5861-claude/exact; I=$HOME/buster-fast-bench/5861-claude/inputs; corpus=$I/corpus; O=/dev/shm/5861-claude; c=$1
rm -rf $O; mkdir -p $O/w $O/c; cd $O/w; ulimit -s 65536
lua_files=($(find $I/lua/src -maxdepth 1 -name '*.c' ! -name luac.c | LC_ALL=C sort))
ct_files=($(find $I/c-testsuite/tests/single-exec -maxdepth 1 -name '*.c' | LC_ALL=C sort))
musl_files=(); declare -A seen=()
for pass in 0 1; do while read -r sub; do dir=$sub; [ $pass = 0 ] && dir=$sub/x86_64; [ -d $dir ] || continue
 while read -r f; do b=${f##*/}; [ -z "${seen[$b]:-}" ] && { seen[$b]=1; musl_files+=("$f"); }; done < <(find $dir -maxdepth 1 -type f -name '*.c' | LC_ALL=C sort)
done < <(find $corpus/libc/musl/src -mindepth 1 -maxdepth 1 -type d | LC_ALL=C sort); done
wd=$O/w
case $c in
sqlite) reps=21; a=(-w -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION -I$corpus/sqlite $corpus/sqlite/sqlite3.c -o $O/w/s.o);;
lua) reps=31; a=(-w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c "${lua_files[@]}");;
musl) reps=15; a=(-w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 -I$corpus/libc/musl/arch/x86_64 -I$corpus/libc/musl/arch/generic -I$corpus/musl-generated/obj/src/internal -I$corpus/libc/musl/src/include -I$corpus/libc/musl/src/internal -I$corpus/musl-generated/obj/include -I$corpus/libc/musl/include -c "${musl_files[@]}");;
ctest) reps=31; a=(-w -c "${ct_files[@]}");;
esac
echo "corpus $c lua ${#lua_files[@]} musl ${#musl_files[@]} ctest ${#ct_files[@]} load $(cat /proc/loadavg)"
ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -4
arms=(); for p in 0 16 32 48 64 80 96 112; do for v in base head; do [ ${#arms[@]} -gt 0 ] && arms+=(:::); arms+=($v-$p $D/bin/cc-$v-$p "${a[@]}"); done; done
$D/bin/wf_bench --cpu 2 --reps $reps --repeat 2 --sibling-max 2 -C $wd --copies 1 --copy-dir $O/c --raw $D/$c${T:-}.raw --pair -- "${arms[@]}" || echo "wf_bench exit $?"
for v in base head; do (cd $wd; taskset -c 2 perf stat -x, -r 5 -e instructions:u,branch-misses:u $D/bin/cc-$v-0 "${a[@]}" 2>&1 >/dev/null | awk -F, -v v=$v '{print "count", v, $3, $1}'); (cd $wd; cat *.o | sha256sum | sed "s/^/objects $v /"); done
echo "load $(cat /proc/loadavg)"; rm -rf $O
