#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
here=$PWD
revision=${1:?compiler checkout}
mode=${2:?printf or profile}
c=$here/$revision/build/compiler
t=/tmp/buster-2546-6b106be2/$revision
out=$here/results/$revision/$mode
export XDG_CACHE_HOME=$t/cache
export LC_ALL=C
unset BUSTER_ARENA_POOL BUSTER_HUGE_PAGES BUSTER_EXIT_HELPER
mkdir -p "$out"
cp hello-printf.c "$t/f/"
context()
{
    date -u +%FT%TZ
    cat /proc/loadavg
    ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -10 || true
    head -1 /var/lib/buster-9700x/owner
}
context > "$out/before.txt"
trap 'context > "$out/after.txt"' EXIT
one='cpus=2,events=cycles-u+cycles-k+instructions-u+instructions-k'
if [[ $mode == printf ]]; then
    taskset -c 2 "$c" -c "$t/f/hello-printf.c" -o "$t/f/hello-printf.o"
    nm -u "$t/f/hello-printf.o" | tee "$out/undefined.txt"
    grep -Eq ' U printf$' "$out/undefined.txt"
    {
        echo "printf-static|$one,warmups=1|$c -static $t/f/hello-printf.c -o $t/f/printf-static"
        echo "printf-dyn|$one,warmups=1|$c $t/f/hello-printf.c -o $t/f/printf-dyn"
    } > "$out/replay.list"
    {
        echo "ts-printf-static|$one,capture|$c --time-stages -static $t/f/hello-printf.c -o $t/f/ts-printf-static"
        echo "ts-printf-dyn|$one,capture|$c --time-stages $t/f/hello-printf.c -o $t/f/ts-printf-dyn"
    } > "$out/clocks.list"
    taskset -c 2 ./procbench --rounds 31 --out "$out" "$out/replay.list" > "$out/runs.tsv"
    taskset -c 2 ./procbench --rounds 11 --out "$out" "$out/clocks.list" > "$out/clocks.tsv"
    for elf in "$t/f/printf-static" "$t/f/printf-dyn"; do
        [[ $(taskset -c 2 timeout 5 "$elf") == 'hello, world' ]]
        stat -c '%n %s bytes' "$elf"
        sha256sum "$elf"
    done
elif [[ $mode == profile ]]; then
    echo "profile-static|cpus=2|$c -static $t/f/hello.c -o $t/f/profile-static" > "$out/replay.list"
    taskset -c 2 "$c" -static "$t/f/hello.c" -o "$t/f/profile-static"
    taskset -c 2 perf record -q -F 19999 -e cycles -o "$out/cycles.data" -- \
        ./procbench --rounds 160 --out "$out" "$out/replay.list" > "$out/runs.tsv"
    perf report -i "$out/cycles.data" --comms compiler --no-children --stdio --sort dso,symbol > "$out/cycles.txt"
    taskset -c 2 perf record -q -e page-faults -c 1 -d -o "$out/faults.data" -- \
        ./procbench --rounds 20 --out "$out" "$out/replay.list" > "$out/fault-runs.tsv"
    perf report -i "$out/faults.data" --comms compiler --no-children --stdio --sort dso,symbol > "$out/faults.txt"
else
    exit 2
fi
