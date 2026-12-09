#!/usr/bin/env bash
# hdr.sh COMPILER FILE [flags]: does the path take the unit; what the preprocessed text has
compiler=$1; file=$2; shift 2
w=/dev/shm/tape-probes-claude; mkdir -p $w; rm -f $w/bails.txt
BUSTER_TEST_TAPE_BAILS=$w/bails.txt BUSTER_EXIT_HELPER=0 taskset -c 2 "$compiler" -c "$@" "$file" -o $w/out.o; echo "status $?"
cat $w/bails.txt 2>/dev/null | cut -c1-200
clang -E "$@" "$file" > $w/pre.i 2>/dev/null; wc -c < $w/pre.i
printf 'nonnull %s format %s enum %s\n' "$(grep -o '__nonnull__' $w/pre.i | wc -l)" "$(grep -o '__format__' $w/pre.i | wc -l)" "$(grep -c -E '(^|[^a-z_])enum($|[^a-z_])' $w/pre.i)"
perf stat -x, -r 3 -e instructions:u,cycles:u -- taskset -c 2 "$compiler" -c "$@" "$file" -o $w/out.o 2>&1 | cut -d, -f1,3
perf stat -x, -r 3 -e instructions:u,cycles:u -- taskset -c 2 "$compiler" -c --no-tape "$@" "$file" -o $w/out.o 2>&1 | cut -d, -f1,3
