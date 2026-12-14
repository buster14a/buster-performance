#!/bin/bash
# count.sh BINARY...: c077's count (sqlite3.c's -c, median of three, as .github/workflows/9700x.yml runs it) for each
# compiler, all in one 9700X hold; with no BINARY, every bin/compiler-* there as the lock is granted. The compilers were
# built in a cloud session with tools/ci/zen5-bundle.sh's settings.
set -u
dir=~/buster-fast-bench/2029-claude
cd "$dir" || exit 1
export EXCLUSIVE_OWNER=claude-2029 EXCLUSIVE_TITLE='c077 count of main merges (nightly snapshot)' EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/2029
unset SOURCE_DATE_EPOCH CPATH C_INCLUDE_PATH
sqlite=/var/lib/buster-9700x/corpora/preprocessor-391e729af658/sqlite
~/buster-fast-bench/exclusive.sh timeout -k 5 300 bash -c '
    sqlite=$1
    shift
    cat /proc/loadavg
    ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -6
    printf "%s  %s\n" 0a409f1633283fa31a9126b11fbfd64a1991c5d30defad07e5745d4667f5e23d "$sqlite/sqlite3.c" | sha256sum --check || exit 1
    if [ $# -eq 0 ]; then
        set -- $(ls bin/compiler-* | grep -v "\.part$")
    fi
    for binary in "$@"; do
        echo "== $binary $(sha256sum < "$binary" | cut -c1-16)"
        taskset -c 2 "$binary" measure-compile --runs 3 --instructions-baseline baseline.txt -- \
            -c -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE "-I$sqlite" "$sqlite/sqlite3.c" 2>&1 |
            grep -E "^(default:|instructions:|measure-compile:)"
        echo "measure-status ${PIPESTATUS[0]}"
    done
    cat /proc/loadavg' count "$sqlite" "$@" >> counts.txt 2>&1
echo "finished-counts $?" >> counts.txt
