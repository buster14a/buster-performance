#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
here=$PWD
sqlite=/var/lib/buster-9700x/corpora/preprocessor-391e729af658/sqlite
outputs=$(mktemp -d /tmp/buster-2540-codex.XXXXXX)
export LC_ALL=C
export EXCLUSIVE_OWNER=2540-codex-6b106bdb
export EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/2540
export CORES_LINK=$EXCLUSIVE_LINK
lock=("$HOME/buster-fast-bench/exclusive.sh")
mkdir -p raw/clocks raw/lists

# Match the workloads in whole-build-672-2026-11-12/scripts/common.sh.
compile_options='-DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE'
shell_options='-DSQLITE_DQS=0 -DSQLITE_ENABLE_FTS4 -DSQLITE_ENABLE_RTREE -DSQLITE_ENABLE_EXPLAIN_COMMENTS -DSQLITE_ENABLE_UNKNOWN_SQL_FUNCTION -DSQLITE_ENABLE_STMTVTAB -DSQLITE_ENABLE_DBPAGE_VTAB -DSQLITE_ENABLE_DBSTAT_VTAB -DSQLITE_ENABLE_BYTECODE_VTAB -DSQLITE_ENABLE_OFFSET_SQL_FUNC -DSQLITE_ENABLE_PERCENTILE -DSQLITE_STRICT_SUBTYPE=1 -DSQLITE_ENABLE_MATH_FUNCTIONS'
export EXCLUSIVE_TITLE='SQLite debug #2540: build procbench'
if [[ ! -x procbench ]]; then
    "${lock[@]}" timeout -k 5 30 cc -std=gnu11 -O2 procbench.c -o procbench >raw/procbench-build.log 2>&1
fi
{
    date -u +%FT%TZ
    uname -sr
    lscpu | sed -n '/^Model name:/p'
    lscpu -e=CPU,CORE,ONLINE
    for cpu in {0..7}; do
        printf 'cpu%s ' "$cpu"
        cat "/sys/devices/system/cpu/cpu$cpu/cpufreq/scaling_governor"
    done
    cat /sys/kernel/mm/transparent_hugepage/enabled
    findmnt -no TARGET,FSTYPE -T "$outputs"
    sha256sum "$sqlite"/{sqlite3.c,shell.c,sqlite3.h,sqlite3ext.h}
    for variant in before merged main; do
        git -C "$variant" rev-parse HEAD
        sha256sum "$variant/build/compiler"
    done
} > raw/environment.txt

for placement in one default; do
    list=raw/lists/$placement.list
    : > "$list"
    if [[ $placement == one ]]; then
        cpus=2
        lanes='--lanes 1'
        allocation=()
    else
        cpus=0-7
        lanes=''
        allocation=()
        if command -v cores > /dev/null; then
            allocation=(cores --all --)
        fi
    fi
    for workload in shell object; do
        for mode in plain debug; do
            for variant in before merged main; do
                label=$placement-$workload-$mode-$variant
                mkdir -p "$outputs/cache-$variant"
                debug=''
                if [[ $mode == debug ]]; then debug='-g'; fi
                if [[ $workload == shell ]]; then
                    arguments="$shell_options $sqlite/shell.c $sqlite/sqlite3.c -lm -o $outputs/$label"
                else
                    arguments="-c $compile_options $sqlite/sqlite3.c -o $outputs/$label"
                fi
                printf '%s|cpus=%s,dir=%s,capture,var=XDG_CACHE_HOME=%s/cache-%s,events=cycles-u+cycles-k+instructions-u+instructions-k|%s/%s/build/compiler --time-stages %s %s -I%s %s\n' \
                    "$label" "$cpus" "$outputs" "$outputs" "$variant" "$here" "$variant" "$lanes" "$debug" "$sqlite" "$arguments" >> "$list"
            done
        done
    done
    # Run one procbench invocation per placement, as in the original record.
    export EXCLUSIVE_TITLE="SQLite debug #2540: $placement lanes"
    export CORES_TITLE=$EXCLUSIVE_TITLE
    "${allocation[@]}" "${lock[@]}" timeout -k 5 75 bash -ec '
        printf "## %s\n" "$1" >> raw/host-load.txt
        head -1 /var/lib/buster-9700x/owner >> raw/host-load.txt
        for phase in before after; do
            if [[ $phase == after ]]; then
                taskset -c "$2" ./procbench --rounds 12 --out raw/clocks "raw/lists/$1.list"
            fi
            {
                printf "%s " "$phase"
                cat /proc/loadavg
                ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -10
            } >> raw/host-load.txt
        done
    ' bash "$placement" "$cpus" > "raw/$placement.tsv" 2>> raw/lock.log
    awk -F '\t' 'NR > 1 { if ($6 != 0 || !($7 > 0)) bad=1 } END { exit (bad || NR != 145) }' "raw/$placement.tsv"
done
cp raw/one.tsv raw/runs.tsv
tail -n +2 raw/default.tsv >> raw/runs.tsv

printf '%s\n' "$outputs"
