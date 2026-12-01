#!/usr/bin/env bash
# smaps.sh OUT BUILD...: sqlite3.c's compile by each build, held at its exit (strace's delay on exit_group) while its
# /proc/PID/smaps is copied to OUT/smaps-BUILD.txt.
set -u
D=$HOME/buster-fast-bench/1213-claude
out=$1; shift
corpus=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
w=/dev/shm/1213-claude/smaps
mkdir -p $w "$out"
cd $w
for v in "$@"; do
    exe=$D/bin/$v
    envs=()
    case $v in w-advised) envs=(BUSTER_TEST_HUGE_ADVICE=1); exe=$D/bin/w ;; w-nowatch) envs=(BUSTER_TEST_HUGE_WATCH=0); exe=$D/bin/w ;; esac
    env "${envs[@]}" strace -f -qq -e trace=exit_group -e inject=exit_group:delay_enter=4000000 -o /dev/null -- taskset -c 2 $exe --lanes 1 -c --predefines $corpus/provenance/gnu17-pinned-predefines.txt --target=x86_64-linux-gnu -march=znver5 -std=gnu17 -nostdinc -isystem $corpus/headers/usr/lib/clang/23/include -isystem $corpus/headers/usr/local/include -isystem $corpus/headers/usr/include $corpus/sqlite/sqlite3.c > /dev/null 2>&1 &
    sleep 2
    pid=$(pgrep -n -f "[t]askset -c 2 $exe" >/dev/null; pgrep -n -x "$(basename $exe)")
    cat /proc/$pid/smaps > "$out/smaps-$v.txt" 2>/dev/null
    echo "$v pid $pid lines $(wc -l < "$out/smaps-$v.txt")"
    wait
done
rm -rf $w
