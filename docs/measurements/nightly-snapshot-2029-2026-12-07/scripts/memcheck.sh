#!/bin/bash
# memcheck.sh COMPILER: is c061's slow sqlite3.c pipeline (Dec 7, five times Dec 5's wall time at the same user cycles)
# the host's huge pages? Its direct mode five times with the kernel's THP and compaction counters around each run, as
# the machine is found, and perf stat's user and kernel cycles. Observation only: nothing on the host is changed. One
# hold. (Benchpress has no /usr/bin/time: the first version's runs all failed at once.)
set -u
dir=~/buster-fast-bench/2029-claude
cd "$dir" || exit 1
export EXCLUSIVE_OWNER=claude-2029 EXCLUSIVE_TITLE='c061 slow-host check: huge pages and compaction (nightly snapshot)' EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/2029
corpus=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
~/buster-fast-bench/exclusive.sh timeout -k 5 240 bash -c '
    compiler=$1
    corpus=$2
    unset CPATH C_INCLUDE_PATH
    export SOURCE_DATE_EPOCH=1792454400
    system=(--predefines "$corpus/provenance/gnu17-pinned-predefines.txt" --clang-features --no-default-config --target=x86_64-linux-gnu -march=znver5 -std=gnu17 -nostdinc -isystem "$corpus/headers/usr/lib/clang/23/include" -isystem "$corpus/headers/usr/local/include" -isystem "$corpus/headers/usr/include")
    counters() { grep -E "^(thp_fault_alloc|thp_fault_fallback|compact_stall|compact_fail|compact_success) " /proc/vmstat | tr "\n" " "; grep Normal /proc/buddyinfo; }
    mkdir -p mem && cd mem || exit 1
    cat /proc/loadavg
    free -m | sed -n 2,3p
    ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -6
    for i in 1 2 3 4 5; do
        before=$(counters)
        taskset -c 2 perf stat -x, -e task-clock,page-faults,cycles:u,cycles:k,instructions:u -o perf-$i.csv -- "$compiler" benchmark-checker-bindings --pipeline --passes 9 --only direct --after-scalar 100 "${system[@]}" "$corpus/sqlite/sqlite3.c" > run-$i.log 2>&1
        echo "run $i status $?"
        grep -E "mode=direct" run-$i.log | sed -E "s/ ns_per_token.*//"
        grep -vE "^#|^$" perf-$i.csv | cut -d, -f1,3 | tr "\n" " "
        echo
        echo "  before: $before"
        echo "  after:  $(counters)"
    done
    cat /proc/loadavg' memcheck "$(readlink -f "$1")" "$corpus" >> memcheck.txt 2>&1
echo "finishedmem $?" >> memcheck.txt
