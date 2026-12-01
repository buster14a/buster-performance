#!/usr/bin/env bash
# peaks.sh OUT BUILD...: sqlite3.c's compile by each build, its /proc/PID/smaps read in a loop while it runs; each
# mapping's (by its start's offset from the arenas' region, else its start) peak AnonHugePages, size and flags to OUT.
set -u
unset CPATH C_INCLUDE_PATH
export SOURCE_DATE_EPOCH=1792454400 LC_ALL=C
D=$HOME/buster-fast-bench/1213-claude
out=$1; shift
corpus=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
w=/dev/shm/1213-claude/peaks
mkdir -p $w "$out"
cd $w
for v in "$@"; do
    envs=(X=1)
    case $v in w-advised) envs=(BUSTER_TEST_HUGE_ADVICE=1) ;; w-nowatch) envs=(BUSTER_TEST_HUGE_WATCH=0) ;; esac
    : > $w/$v.smaps
    env "${envs[@]}" taskset -c 2 $D/bin/w --lanes 1 -c --predefines $corpus/provenance/gnu17-pinned-predefines.txt --target=x86_64-linux-gnu -march=znver5 -std=gnu17 -nostdinc -isystem $corpus/headers/usr/lib/clang/23/include -isystem $corpus/headers/usr/local/include -isystem $corpus/headers/usr/include $corpus/sqlite/sqlite3.c > /dev/null 2>&1 &
    pid=$!
    n=0
    while kill -0 $pid 2> /dev/null; do
        { echo "SAMPLE $n"; cat /proc/$pid/smaps 2> /dev/null; } >> $w/$v.smaps
        n=$((n + 1))
    done
    wait $pid
    echo "$v status $? samples $n"
    awk -v name=$v '
        /^SAMPLE/ { next }
        /^[0-9a-f]+-[0-9a-f]+ / { split($1, a, "-"); start = strtonum("0x" a[1]); end = strtonum("0x" a[2]); key = a[1] }
        /^AnonHugePages:/ { ahp = $2 }
        /^VmFlags:/ { flags = substr($0, 10); if (ahp > peak[key]) { peak[key] = ahp }; size[key] = (end - start) / 1048576; fl[key] = flags }
        END { for (k in peak) if (peak[k] > 0) { printf "%s %s size=%.0fMB peak_ahp=%dMB flags=%s\n", name, k, size[k], peak[k] / 1024, fl[k]; total += peak[k] }
              printf "%s total-of-peaks %dMB\n", name, total / 1024 }' $w/$v.smaps | sort -k4 > "$out/peaks-$v.txt"
    cat "$out/peaks-$v.txt"
done
rm -rf $w
