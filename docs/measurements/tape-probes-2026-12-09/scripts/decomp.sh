#!/usr/bin/env bash
# decomp.sh COMPILER LIST PATTERN...: for the list's first unit matching each PATTERN, the path's and the full
# pipeline's user instructions and cycles (mean of 5, CPU 2, -w) for the unit, for its macro definitions alone
# (clang -E -dM less the predefined ones) and for its declarations alone (clang -E -P).
compiler=$1; list=$2; shift 2
work=/dev/shm/tape-probes-claude; mkdir -p "$work"
export BUSTER_EXIT_HELPER=0
stat_one()
{
    if timeout -k 2 40 perf stat -x, -r "$1" -e instructions:u,cycles:u -o "$work/stat.txt" -- taskset -c 2 "${@:2}" > /dev/null 2> "$work/err.txt"; then
        awk -F, '$3 ~ /instructions/ { i = $1 } $3 ~ /cycles/ { c = $1 } END { printf "%s\t%s", i, c }' "$work/stat.txt"
    else
        printf -- '-\t-'
    fi
}
for pattern in "$@"; do
    line=$(grep -m1 -- "$pattern" "$list")
    IFS=$'\t' read -r -a fields <<< "$line"
    args=(); skip=0; source=
    for ((i = 1; i < ${#fields[@]}; i += 1)); do
        a=${fields[i]}
        if [ "$skip" -eq 1 ]; then skip=0; continue; fi
        case $a in -Wall|-c) ;; -o) skip=1 ;; *.c) source=$a ;; *) args+=("$a") ;; esac
    done
    clang "${args[@]}" -w -E -P "$source" > "$work/decl.c" 2> /dev/null
    clang "${args[@]}" -w -E -dM "$source" 2> /dev/null | sort > "$work/all.defs"
    clang "${args[@]}" -w -E -dM -x c /dev/null 2> /dev/null | sort > "$work/pre.defs"
    awk 'NR == FNR { n = $2; sub(/\(.*/, "", n); pre[n] = 1; next } { n = $2; sub(/\(.*/, "", n); if (!(n in pre)) print }' "$work/pre.defs" "$work/all.defs" > "$work/defs.c"
    cp "$work/defs.c" "$work/defs.h"; printf '#include "defs.h"\n' > "$work/hdefs.c"
    : > "$work/empty.c"
    for part in unit:"$source" defs:"$work/defs.c" hdefs:"$work/hdefs.c" decl:"$work/decl.c" empty:"$work/empty.c"; do
        name=${part%%:*}; file=${part#*:}
        rm -f "$work/bails.txt"
        BUSTER_TEST_TAPE_BAILS=$work/bails.txt taskset -c 2 "$compiler" "${args[@]}" -w -c "$file" -o "$work/unit.o" > /dev/null 2>&1
        bail=-; [ -s "$work/bails.txt" ] && bail=$(head -1 "$work/bails.txt" | cut -f1 | cut -c1-80)
        printf '%s\t%s\t%s\t%s\t%s\t%s\t%s\n' "${source##*/}" "$name" "$(wc -l < "$work/defs.c")" "$(wc -c < "$file")" "$(stat_one 5 "$compiler" "${args[@]}" -w -c "$file" -o "$work/unit.o")" "$(stat_one 2 "$compiler" --no-tape "${args[@]}" -w -c "$file" -o "$work/unit.o")" "$bail"
    done
done
rm -f "$work"/decl.c "$work"/defs.c "$work"/defs.h "$work"/hdefs.c "$work"/*.defs "$work"/empty.c
