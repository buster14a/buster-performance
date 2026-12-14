#!/usr/bin/env bash
# units.sh COMPILER LIST OUT.tsv FIRST LAST [flags]: each unit of a command list (tab-separated: directory, then
# the arguments, of which -Wall is replaced by the flags given) compiled on CPU 2: the main file's bytes, the
# path's user instructions and cycles (mean of 3), the full pipeline's (1 run), and why the path left it.
set -u
compiler=$1; list=$2; out=$3; first=$4; last=$5; flags=${6:-}
work=/dev/shm/tape-probes-claude; mkdir -p "$work"
stat_one()
{
    local log=$work/stat.txt
    if timeout -k 2 30 perf stat -x, -r "$1" -e instructions:u,cycles:u -o "$log" -- taskset -c 2 "${@:2}" > /dev/null 2> "$work/err.txt"; then
        awk -F, '$3 ~ /instructions/ { i = $1 } $3 ~ /cycles/ { c = $1 } END { printf "%s %s", i, c }' "$log"
    else
        printf -- '- -'
    fi
}
sed -n "${first},${last}p" "$list" | while IFS= read -r line; do
    IFS=$'\t' read -r -a fields <<< "$line"
    args=()
    source=
    skip=0
    for ((i = 1; i < ${#fields[@]}; i += 1)); do
        a=${fields[i]}
        if [ "$skip" -eq 1 ]; then skip=0; continue; fi
        case $a in
            -Wall) for f in $flags; do args+=("$f"); done ;;
            -o) skip=1 ;;
            *.c) source=$a; args+=("$a") ;;
            *) args+=("$a") ;;
        esac
    done
    args+=(-o "$work/unit.o")
    bytes=$(stat -c %s "$source")
    rm -f "$work/bails.txt"
    BUSTER_TEST_TAPE_BAILS=$work/bails.txt BUSTER_EXIT_HELPER=0 timeout -k 2 30 taskset -c 2 "$compiler" "${args[@]}" > /dev/null 2> "$work/err.txt"
    status=$?
    bail=-
    if [ -s "$work/bails.txt" ]; then bail=$(head -1 "$work/bails.txt" | cut -f1 | cut -c1-100); fi
    if [ "$status" -ne 0 ]; then bail="exit $status"; fi
    read -r ti tc <<< "$(BUSTER_EXIT_HELPER=0 stat_one 3 "$compiler" "${args[@]}")"
    read -r fi fc <<< "$(BUSTER_EXIT_HELPER=0 stat_one 1 "$compiler" --no-tape "${args[@]}")"
    printf '%s\t%s\t%s\t%s\t%s\t%s\t%s\n' "${source##*/musl/}" "$bytes" "$ti" "$tc" "$fi" "$fc" "$bail" >> "$out"
done
