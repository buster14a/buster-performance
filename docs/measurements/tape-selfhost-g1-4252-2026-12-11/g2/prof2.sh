#!/bin/bash
# prof2.sh DIR NAMES...: each compiler's sqlite3.c plain -c under perf record -e instructions:u -c 1000 (taskset -c 2),
# three runs each; each symbol's summed period over the runs, divided by 3 (NAME.syms2: period<TAB>symbol).
dir=$1; shift
cd "$dir" || exit 1
K=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
sqlite=$K/sqlite
options=(-c -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE "-I$sqlite" "$sqlite/sqlite3.c")
for name in "$@"; do
    rm -f $name.raw2
    for r in 1 2 3; do
        taskset -c 2 perf record -q -e instructions:u -c 1000 -o $name.perf ./$name "${options[@]}" -o /dev/null > /dev/null 2>&1
        perf report -q -i $name.perf --stdio --sort sym -F period,sym 2>/dev/null >> $name.raw2
        rm -f $name.perf
    done
    awk '{p=$1; $1=""; s[$0]+=p} END {for (k in s) printf "%d\t%s\n", s[k]/3, k}' $name.raw2 | sort -t "	" -k1,1nr > $name.syms2
    echo "$name total $(awk -F'\t' '{t+=$1} END {print t}' $name.syms2)"
done
