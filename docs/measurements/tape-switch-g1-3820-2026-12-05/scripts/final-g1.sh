#!/bin/bash
# buster#3820's G1 at the switch's last commit (2026-12-05): the default -c of FINAL (the tape path, then the full
# pipeline) against DIRECT's -c (c84011a1, the branch before the switch: the direct path, then the full pipeline), each
# a Release build of its own tree on the 9700X. The inputs, lists, rounds and timing are the first G1 run's
# (setup.sh, compile-job.sh): sqlite3.c, Lua 5.4.8's 33 units and an empty unit 500 times, 11 rounds, musl's 1,355
# units 5, after a warm-up round 0, the paths' order alternating a round, on CPU 2. A census first logs each path's
# reasons for leaving a unit, untimed. Every build, the census and each corpus's rounds hold the lock on their own.
set -uo pipefail
W=$HOME/buster-fast-bench/3820-claude-g1
T=/tmp/3820-claude-g1
F=$W/results/final
O=$HOME/buster-fast-bench/compare-claude-hlhm2c
CORPUS=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
SQLITE=$CORPUS/sqlite
MUSL=$CORPUS/libc/musl
MUSLGEN=$CORPUS/musl-generated
LUA=$O/inputs/lua-5.4.8/src
FINAL=efe9005a75bb811d2d998d16c914145a0174d7b8
DIRECT=c84011a1f0fa8f7aceec75da863311f04f2b5401
export EXCLUSIVE_OWNER=3820-claude-g1 EXCLUSIVE_TITLE="buster#3820 step 1: G1 at the switch's last commit" EXCLUSIVE_LINK=https://github.com/buster14a/buster/pull/4132
LOCK=$HOME/buster-fast-bench/exclusive.sh
mkdir -p $F/lists $F/census $F/compile
snapshot() { echo "== $1 $(date -Is) loadavg $(cat /proc/loadavg)"; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -8; }
make_tree() # dir commit name
{
    local dir=$1 commit=$2 name=$3
    if [ ! -x $dir/build/compiler ]; then
        rm -rf "${dir:?}"
        git init -q $dir
        git -C $dir fetch -q --depth 1 https://github.com/buster14a/buster $commit
        git -C $dir checkout -q --detach FETCH_HEAD
        (cd $dir && $LOCK timeout -k 15 900 ./build.sh --config Release) > $F/build.$name.log 2>&1
    fi
    git -C $dir rev-parse HEAD > $F/$name.commit
    [ -x $dir/build/compiler ]
}
make_tree $T/final-tree $FINAL final || { echo build-failed final; exit 1; }
make_tree $T/direct-tree $DIRECT direct || { echo build-failed direct; exit 1; }
echo builds-done $(date -Is)
declare -A BIN=( [tape]=$T/final-tree/build/compiler [direct]=$T/direct-tree/build/compiler )
lua_units="lapi lcode lctype ldebug ldo ldump lfunc lgc llex lmem lobject lopcodes lparser lstate lstring ltable ltm lundump lvm lzio lauxlib lbaselib lcorolib ldblib liolib lmathlib loadlib loslib lstrlib ltablib lutf8lib linit lua"
sqlite_flags="-DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I$SQLITE -I$O/inputs"
lua_flags="-std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX"
musl_flags="-std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 -I$MUSL/arch/x86_64 -I$MUSL/arch/generic -I$MUSLGEN/obj/src/internal -I$MUSL/src/include -I$MUSL/src/internal -I$MUSLGEN/obj/include -I$MUSL/include"
for c in tape direct; do
    cc=${BIN[$c]}
    echo "$cc $sqlite_flags -c $SQLITE/sqlite3.c -o sqlite3.o" > $F/lists/sqlite.$c
    for u in $lua_units; do echo "$cc $lua_flags -c $LUA/$u.c -o $u.o"; done > $F/lists/lua.$c
    while read -r u; do echo "$cc $musl_flags -c $MUSL/$u -o $(echo $u | tr / _ | sed 's/\.c$/.o/')"; done < $O/lists/musl.units > $F/lists/musl.$c
    for i in $(seq 1 500); do echo "$cc -c $W/empty.c -o empty.o"; done > $F/lists/empty.$c
done
wc -l $F/lists/* | tail -1
census()
{
    snapshot before
    for corpus in sqlite lua musl empty; do
        for c in tape direct; do
            o=$T/final-census/$corpus/$c
            rm -rf "${o:?}"
            mkdir -p $o
            log=$F/census/$corpus.$c.bails
            : > $log
            if [ $c = tape ]; then
                BUSTER_TEST_TAPE_BAILS=$log $W/runlist -C $o -s $F/census/$corpus.$c.status $F/lists/$corpus.$c
            else
                BUSTER_TEST_DIRECT_BAILS=$log $W/runlist -C $o -s $F/census/$corpus.$c.status $F/lists/$corpus.$c
            fi
        done
    done
    snapshot after
}
compile()
{
    local corpus=$1 rounds=$2 r=$F/compile/$1 i c order o
    mkdir -p $r
    snapshot before
    for i in $(seq 0 $rounds); do
        order="tape direct"
        [ $((i % 2)) = 1 ] && order="direct tape"
        for c in $order; do
            o=$T/final-obj/$corpus/$c.$i
            rm -rf "${o:?}"
            mkdir -p $o
            perf stat -x, -o $r/$c.perf.$i -e task-clock,cycles:u,instructions:u,cycles:k -- taskset -c 2 $W/runlist -C $o -s $r/$c.status.$i $F/lists/$corpus.$c > $r/$c.wall.$i 2> $r/$c.stderr.$i
        done
        rm -rf "${T:?}/final-obj/$corpus"
    done
    snapshot after
}
export -f census compile snapshot
export W T F
$LOCK timeout -k 15 600 bash -c census > $F/census/hold.log 2>&1
rm -rf "${T:?}/final-census"
echo census-done $(date -Is)
for corpus in sqlite lua empty; do $LOCK timeout -k 15 900 bash -c "compile $corpus 11" > $F/compile/$corpus.hold.log 2>&1; done
$LOCK timeout -k 15 900 bash -c "compile musl 5" > $F/compile/musl.hold.log 2>&1
echo compiles-done $(date -Is)
median() { sort -g | awk '{ v[NR] = $1 } END { if (NR % 2) print v[(NR + 1) / 2]; else print (v[NR / 2] + v[NR / 2 + 1]) / 2 }'; }
field() { awk -F, -v e="$1" '$3 == e { print $1 }' "${@:2}"; }
{
    printf 'compile\tpath\truns\ttask-clock ms\tcycles:u\tinstructions:u\tcycles:k\n'
    for corpus in sqlite lua musl empty; do
        for path in direct tape; do
            files=$(ls "$F/compile/$corpus/$path".perf.* | grep -v '\.perf\.0$')
            printf '%s\t%s\t%s' "$corpus" "$path" "$(echo "$files" | wc -l)"
            for event in task-clock cycles:u instructions:u cycles:k; do
                printf '\t%s' "$(for f in $files; do field "$event" "$f"; done | median)"
            done
            printf '\n'
        done
    done
} > $F/summary.tsv
echo final-g1-done $(date -Is)
