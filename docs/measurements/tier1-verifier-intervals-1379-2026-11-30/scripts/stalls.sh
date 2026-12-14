#!/bin/bash
# Issue 1379 (session p8stzc): dispatch-slot, store-to-load and cache counters of whole sqlite3.c --tier1 compiles for
# several compilers, the order rotated each round. Usage: stalls.sh LABEL ROUNDS NAME=COMPILER... (takes the lock itself)
set -uo pipefail
cd "$(dirname "$0")"
if [[ "${1:-}" != locked ]]; then
    export EXCLUSIVE_OWNER=claude-1379-p8 EXCLUSIVE_TITLE="Issue 1379: stall counters of candidates" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/1379
    "$HOME/buster-fast-bench/exclusive.sh" timeout 1200 bash "$PWD/stalls.sh" locked "$@"
    touch out/$1-stalls.done
    exit
fi
shift
label=$1; rounds=$2; shift 2
export SOURCE_DATE_EPOCH=1792454400
unset CPATH C_INCLUDE_PATH
sq=/var/lib/buster-9700x/corpora/preprocessor-391e729af658/sqlite
mkdir -p out
out=out/$label-stalls.csv
: > $out
names=("$@")
n=${#names[@]}
events=cycles:u,instructions:u,de_no_dispatch_per_slot.no_ops_from_frontend:u,de_no_dispatch_per_slot.backend_stalls:u,ls_bad_status2.stli_other:u,l1-dcache-load-misses:u
for ((r=0; r<rounds; r++)); do
    for ((k=0; k<n; k++)); do
        entry=${names[$(( (k + r) % n ))]}
        name=${entry%%=*}; compiler=${entry#*=}
        taskset -c 2 perf stat -x, -e $events -o out/$label-stat.tmp "$compiler" -c -w --tier1 --lanes=1 -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 "-I$sq" "$sq/sqlite3.c" -o out/$label-stalls.o
        sed -n "s/^\([0-9.]*\),,\([^,]*\),.*/$r,$name,\2,\1/p" out/$label-stat.tmp >> $out
    done
done
rm -f out/$label-stat.tmp
