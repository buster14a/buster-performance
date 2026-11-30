#!/bin/bash
# Issue 1379: cycle profile and annotation of the verifier's functions on a --tier1 sqlite3.c compile.
# Usage: annotate.sh COMPILER LABEL  (takes the lock itself)
set -euo pipefail
cd "$(dirname "$0")"
if [[ "${1:-}" != locked ]]; then
    export EXCLUSIVE_OWNER=claude-1379 EXCLUSIVE_TITLE="Issue 1379: verifier cycle profile and annotation" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/1379
    exec "$HOME/buster-fast-bench/exclusive.sh" timeout 400 bash "$PWD/annotate.sh" locked "$@"
fi
shift
compiler=$1
label=$2
export SOURCE_DATE_EPOCH=1792454400
unset CPATH C_INCLUDE_PATH
sq=/var/lib/buster-9700x/corpora/preprocessor-391e729af658/sqlite
lua=$HOME/buster-fast-bench/3309-claude/inputs/lua-5.4.8/src
mkdir -p out
{ cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -8; } > out/$label-annotate.load
taskset -c 2 perf record -q -e cycles:u -c 100003 -o out/$label-ann.data -- bash -c 'for i in 1 2 3 4 5; do "$@" || exit; done' bash "$compiler" -c -w --tier1 --lanes=1 -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 "-I$sq" "$sq/sqlite3.c" -o out/$label-ann.o
{ cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -8; } >> out/$label-annotate.load
perf report -i out/$label-ann.data --stdio --no-children --percent-limit 0 -n --show-total-period --sort symbol > out/$label-ann.report 2>/dev/null
for fn in ir_check_rows ir_check_dominance ir_cfg_validated tier1_liveness_validate_plan ir_check_joins; do
    sym=$(grep -o "\] ${fn}[.a-z_]*" out/$label-ann.report | head -1 | cut -c3-)
    if [[ -n "$sym" ]]; then
        perf annotate -i out/$label-ann.data --stdio -s "$sym" --percent-limit 0.4 > out/$label-ann-$fn.txt 2>/dev/null || true
    fi
done
sha256sum out/$label-ann.o
