#!/bin/bash
# Issue 1379 (session p8stzc): interleaved timed compiles (time-runs, a Williams design) of base and head at four
# placements of main_unit_backend.c's code, on one input. Usage: placements.sh LABEL INPUT(sqlite|lua) RUNS BASE HEAD
set -uo pipefail
cd "$(dirname "$0")"
if [[ "${1:-}" != locked ]]; then
    export EXCLUSIVE_OWNER=claude-1379-p8 EXCLUSIVE_TITLE="Issue 1379: time base and head compiles over placements" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/1379
    "$HOME/buster-fast-bench/exclusive.sh" timeout 1200 bash "$PWD/placements.sh" locked "$@"
    touch out/$1/placements-$2.done
    exit
fi
shift
label=$1; input=$2; runs=$3; base_dir=$4; head_dir=$5
export SOURCE_DATE_EPOCH=1792454400
unset CPATH C_INCLUDE_PATH
sq=/var/lib/buster-9700x/corpora/preprocessor-391e729af658/sqlite
lua=$HOME/buster-fast-bench/3309-claude/inputs/lua-5.4.8/src
out=out/$label/placements-$input
mkdir -p $out
if [[ $input == sqlite ]]; then
    args=(-c -w --tier1 --lanes=1 -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 "-I$sq" "$sq/sqlite3.c")
else
    args=(-c -w --tier1 --lanes=1 "-I$lua" "$lua/lvm.c")
fi
builds=()
for shift in 0 1088 2176 3264; do
    builds+=(--build base "$PWD/shifts-$base_dir/compiler-$shift" --build head "$PWD/shifts-$head_dir/compiler-$shift")
done
{ cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -8; } > $out/load-before.txt
taskset -c 2 "$PWD/shifts-$base_dir/compiler-0" time-runs --runs "$runs" --warmups 1 "${builds[@]}" --list "${args[@]}" -o "$PWD/$out/current.o" > $out/timing.txt 2> $out/timing.err
{ cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -8; } > $out/load-after.txt
sha256sum $out/current.o > $out/current.sha256
