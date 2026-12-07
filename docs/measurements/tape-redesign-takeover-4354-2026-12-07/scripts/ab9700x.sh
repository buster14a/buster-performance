#!/bin/bash
# ab9700x.sh: the tape path's compile time, main against #4354's head, on the 9700X (buster#3743, PR #4354).
# Run inside one exclusive.sh hold. Trees: $W/trees/{main,new}/build/compiler (Release, BUSTER_DEBUG_INFO=0).
# Each round compiles every case by both trees in an order that alternates with the round, on CPU 2 (taskset),
# one perf stat a compile; the first round is a warm-up and is not counted.
set -uo pipefail
W=$HOME/buster-fast-bench/3743-claude-takeover
CORPUS=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
SQLITE=$CORPUS/sqlite
MUSL=$CORPUS/libc/musl
MUSLGEN=$CORPUS/musl-generated
LUA=$HOME/buster-fast-bench/1213-claude/lua-5.4.8/src
RAD=$HOME/buster-fast-bench/3743-claude/rad/raddebugger
ROUNDS=${ROUNDS:-7}
out=$W/results/${1:-run}
mkdir -p $out /dev/shm/3743-takeover
obj=/dev/shm/3743-takeover/o.o
rad_flags="-O0 -DBUILD_DEBUG=1 -mcx16 -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf -w -I$RAD/src/ -I$RAD/local/ $(pkg-config --cflags freetype2 2>/dev/null)"
sqlite_flags="-DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I$SQLITE"
lua_flags="-std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX"
musl_flags="-std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 -I$MUSL/arch/x86_64 -I$MUSL/arch/generic -I$MUSLGEN/obj/src/internal -I$MUSL/src/include -I$MUSL/src/internal -I$MUSLGEN/obj/include -I$MUSL/include -w"
# Cases: name, then a file that lists one compile's arguments per line (a set of compiles is timed as one case).
cases=$out/cases
mkdir -p $cases
echo "-c $sqlite_flags $SQLITE/sqlite3.c" > $cases/sqlite
: > $cases/lua
for u in lapi lcode lctype ldebug ldo ldump lfunc lgc llex lmem lobject lopcodes lparser lstate lstring ltable ltm lundump lvm lzio lauxlib lbaselib lcorolib ldblib liolib lmathlib loadlib loslib lstrlib ltablib lutf8lib linit lua; do
    echo "-c $lua_flags $LUA/$u.c" >> $cases/lua
done
for u in metagen/metagen_main raddbg_server/raddbg_server_main radbin/radbin_main linker/lnk raddbg/raddbg_main; do
    echo "-c $rad_flags $RAD/src/$u.c" > $cases/rad_$(basename $u)
done
find $MUSL/src -name '*.c' | sort | sed "s|^|-c $musl_flags |" > $cases/musl
printf '#include <immintrin.h>\nint f(void) { return 0; }\n' > /dev/shm/3743-takeover/imm.c
echo "-c -march=znver5 /dev/shm/3743-takeover/imm.c" > $cases/immintrin
run_case() # tree case -> task-clock ms, user cycles and user instructions of the case's compiles, one perf stat
{
    local cc=$W/trees/$1/build/compiler
    taskset -c 2 perf stat -x, -e task-clock,cycles:u,instructions:u -o /dev/shm/3743-takeover/stat \
        sh -c 'while read -r line; do "$0" $line -o "$1" > /dev/null 2>&1; done < "$2"' $cc $obj $cases/$2
    awk -F, '/task-clock/ { t = $1 } /cycles:u/ { c = $1 } /instructions:u/ { i = $1 } END { printf "%.3f\t%.0f\t%.0f", t, c, i }' /dev/shm/3743-takeover/stat
}
echo "== before $(date -Is) loadavg $(cat /proc/loadavg)" > $out/host.txt
# Objects: the tape path's, and the same bytes from both trees where nothing in the change should move them.
for c in $(ls $cases); do
    for t in main new; do
        head -1 $cases/$c | { read -r line; $W/trees/$t/build/compiler $line -o $obj > /dev/null 2>&1; echo "$c $t $? $(readelf -p .comment $obj 2>/dev/null | grep -o -E 'buster[^ ]*' | head -1) $(sha256sum < $obj | cut -c1-16)"; }
    done
done > $out/objects.txt
printf 'round\tcase\ttree\ttask_ms\tcycles_u\tins_u\n' > $out/runs.tsv
for r in $(seq 0 $ROUNDS); do
    for c in $(ls $cases); do
        if [ $((r % 2)) -eq 0 ]; then order="main new"; else order="new main"; fi
        for t in $order; do
            printf '%s\t%s\t%s\t%s\n' $r $c $t "$(run_case $t $c)" >> $out/runs.tsv
        done
    done
done
echo "== after $(date -Is) loadavg $(cat /proc/loadavg)" >> $out/host.txt
rm -rf /dev/shm/3743-takeover
# Medians over rounds 1..ROUNDS.
awk -F'\t' 'NR > 1 && $1 > 0 { k = $2 "\t" $3; v[k] = v[k] " " $4; c[k] = c[k] " " $5; n[k] = n[k] " " $6 }
    END { for (k in v) { m = split(v[k], a, " "); asort(a); split(c[k], b, " "); asort(b); split(n[k], d, " "); asort(d); h = int((m + 1) / 2); printf "%s\t%.3f\t%.0f\t%.0f\n", k, a[h], b[h], d[h] } }' $out/runs.tsv | sort > $out/medians.tsv
cat $out/medians.tsv
