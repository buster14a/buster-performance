#!/usr/bin/env bash
# perf stat counts (instructions, cycles, branch misses) of base and head buster-wf-cc-p0 compiles, one lock grant each.
set -uo pipefail
W=$HOME/buster-fast-bench/5287-claude
export PATH=$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin:$PATH
out=$(realpath -m "$1"); mkdir -p "$out"
corpus=$W/inputs/corpus
rad_build=$W/inputs/raddebugger/build
rad_inc=(-nostdinc -I../src -I../local)
for flag in $(pkg-config --cflags freetype2 2>/dev/null || true); do rad_inc+=("$flag"); done
rad_inc+=(-isystem "$(clang -print-resource-dir)/include" -isystem /usr/include/x86_64-linux-gnu -isystem /usr/include)
rad_flags=(-c -w -O0 -mcx16 -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 '-DBUILD_GIT_HASH="5b0d5f6"' -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103 "${rad_inc[@]}")
cnt() {
    local label=$1 arm=$2 cwd=$3; shift 3
    (cd "$cwd" && "$W/lock.sh" timeout -k 5 300 perf stat -x, -r 11 -e instructions:u,cycles:u,branch-misses:u,instructions:k -- taskset -c 2 "$W/bin/$arm/buster-wf-cc-p0" "$@" -o /dev/shm/cnt5287.o) 2> "$out/$label-$arm.csv"
    grep -E "instructions|cycles|branch-misses" "$out/$label-$arm.csv" | awk -F, -v l="$label" -v a="$arm" '{printf "%s %s %s %s (+-%s)\n", l, a, $3, $1, $4}'
}
for arm in base head; do
    cnt raddbg $arm "$rad_build" "${rad_flags[@]}" ../src/raddbg/raddbg_main.c
    cnt radbin $arm "$rad_build" "${rad_flags[@]}" ../src/radbin/radbin_main.c
    cnt lnk $arm "$rad_build" "${rad_flags[@]}" ../src/linker/lnk.c
    cnt sqlite3 $arm /dev/shm -w -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION "-I$corpus/sqlite" "$corpus/sqlite/sqlite3.c"
done
rm -f /dev/shm/cnt5287.o
echo CNT-DONE
