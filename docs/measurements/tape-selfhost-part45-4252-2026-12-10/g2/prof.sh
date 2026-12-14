#!/bin/bash
# prof.sh DIR NAMES...: each compiler's sqlite3.c plain -c under perf record -e instructions:u (taskset -c 2), then each
# symbol's instruction samples' period, for a per-symbol diff.
dir=$1; shift
cd "$dir" || exit 1
K=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
sqlite=$K/sqlite
options=(-c -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE "-I$sqlite" "$sqlite/sqlite3.c")
for name in "$@"; do
    taskset -c 2 perf record -q -e instructions:u -c 2000 -o $name.perf ./$name "${options[@]}" -o /dev/null > /dev/null 2>&1
    perf report -q -i $name.perf --stdio --sort sym -F period,sym 2>/dev/null | awk '{p=$1; $1=""; print p "\t" $0}' > $name.syms
    rm -f $name.perf
    echo "$name $(awk -F'\t' '{s+=$1} END {print s}' $name.syms)"
done
