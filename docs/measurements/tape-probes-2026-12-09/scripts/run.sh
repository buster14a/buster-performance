#!/usr/bin/env bash
# Scaling probes of the tape path on the 9700X. Called under exclusive.sh with a timeout:
#   run.sh COMPILER OUT.tsv KIND:N...
# For each KIND: the unit at N and at 4N, compiled `-c -w` pinned to CPU 2; perf stat's user instructions and
# cycles (mean of 3 after one warm run), whether the path left the unit, and the full pipeline's count at N.
set -u
compiler=$1
out=$2
shift 2
here=$(cd -- "$(dirname -- "$0")" && pwd)
work=/dev/shm/tape-probes-claude
flags=${PROBE_FLAGS:--w}
mode=${PROBE_MODE:--c}
mkdir -p "$work"
{
    printf '# %s load ' "$(date -u +%FT%TZ)"
    cat /proc/loadavg
    ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -6 | sed 's/^/# /'
} >> "$out"
stat_one()
{
    # prints "instructions cycles" (user), or "- -" on failure
    local log=$work/stat.txt
    if timeout -k 2 30 perf stat -x, -r "$1" -e instructions:u,cycles:u -o "$log" -- taskset -c 2 "${@:2}" > /dev/null 2> "$work/err.txt"; then
        awk -F, '$3 ~ /instructions/ { i = $1 } $3 ~ /cycles/ { c = $1 } END { printf "%s %s", i, c }' "$log"
    else
        printf -- '- -'
    fi
}
for item in "$@"; do
    kind=${item%%:*}
    n=${item##*:}
    for scale in 1 4; do
        count=$((n * scale))
        source=$work/$kind.c
        "$here/gen" "$kind" "$count" > "$source"
        bytes=$(stat -c %s "$source")
        rm -f "$work/bails.txt"
        BUSTER_TEST_TAPE_BAILS=$work/bails.txt BUSTER_EXIT_HELPER=0 timeout -k 2 30 taskset -c 2 "$compiler" $mode $flags "$source" -o "$work/out.o" > /dev/null 2> "$work/err.txt"
        status=$?
        bail=-
        if [ -s "$work/bails.txt" ]; then bail=$(head -1 "$work/bails.txt" | cut -c1-80 | tr '\t' ' '); fi
        if [ "$status" -ne 0 ]; then bail="exit $status: $(head -1 "$work/err.txt" | cut -c1-80 | tr '\t' ' ')"; fi
        read -r instructions cycles <<< "$(BUSTER_EXIT_HELPER=0 stat_one 3 "$compiler" $mode $flags "$source" -o "$work/out.o")"
        full_i=-
        full_c=-
        if [ "$scale" -eq 1 ]; then
            read -r full_i full_c <<< "$(BUSTER_EXIT_HELPER=0 stat_one 1 "$compiler" $mode $flags --no-tape "$source" -o "$work/out.o")"
        fi
        printf '%s\t%s\t%s\t%s\t%s\t%s\t%s\t%s\n' "$kind" "$count" "$bytes" "$instructions" "$cycles" "$full_i" "$full_c" "$bail" >> "$out"
        rm -f "$source"
    done
done
{
    printf '# %s load ' "$(date -u +%FT%TZ)"
    cat /proc/loadavg
} >> "$out"
