#!/bin/bash
# Count sqlite3.c's default-compile user instructions with each shipped binary, as c077 does (taskset -c 2,
# measure-compile --runs 3). Arguments: DIR then pairs MODE:SHA, MODE "tape" (before #4132, --tape -c) or "plain" (-c).
# Run under exclusive.sh; prints one "COUNT sha mode median" line per binary.
set -u
dir=$1
shift
sqlite=/var/lib/buster-9700x/corpora/preprocessor-391e729af658/sqlite
printf '%s  %s\n' 0a409f1633283fa31a9126b11fbfd64a1991c5d30defad07e5745d4667f5e23d "$sqlite/sqlite3.c" | sha256sum --check || exit 1
echo 158648585 > "$dir/baseline.txt"
echo "nmi_watchdog=$(cat /proc/sys/kernel/nmi_watchdog) $(date -u +%FT%TZ)"
for pair in "$@"
do
    mode=${pair%%:*}
    sha=${pair#*:}
    exe="$dir/$sha.compiler"
    flag=()
    if [ "$mode" = tape ]
    then
        flag=(--tape)
    fi
    work=$(mktemp -d "$dir/work.XXXXXX")
    echo "=== $sha $mode $(sha256sum "$exe" | cut -c1-16)"
    (cd "$work" && taskset -c 2 "$exe" measure-compile --runs 3 --instructions-baseline "$dir/baseline.txt" -- "${flag[@]}" -c -DSQLITE_OMIT_LOAD_EXTENSION \
        -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE "-I$sqlite" "$sqlite/sqlite3.c") 2>&1 | tee "$dir/$sha.$mode.out"
    echo "exit ${PIPESTATUS[0]}"
    rm -rf "$work"
done
echo "COUNT DONE"
