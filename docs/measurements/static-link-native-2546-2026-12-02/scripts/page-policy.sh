#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
here=$PWD
revision=${1:?compiler checkout}
c=$here/$revision/build/compiler
t=/tmp/buster-2546-6b106be2/$revision
out=$here/results/$revision/page-policy
export XDG_CACHE_HOME=$t/cache
export LC_ALL=C
unset BUSTER_ARENA_POOL BUSTER_HUGE_PAGES BUSTER_EXIT_HELPER
mkdir -p "$out"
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
for policy in default base huge; do
    vars=
    if [[ $policy == base ]]; then vars=,var=BUSTER_HUGE_PAGES=0; fi
    if [[ $policy == huge ]]; then vars=,var=BUSTER_HUGE_PAGES=1; fi
    printf '%s|%s|%s -static %s -o %s\n' "static-$policy" "$one$vars,warmups=1" "$c" "$t/f/hello.c" "$t/f/pages-$policy"
    printf '%s|%s|%s --time-stages -static %s -o %s\n' "ts-static-$policy" "$one$vars,capture" "$c" "$t/f/hello.c" "$t/f/ts-pages-$policy" >&3
done > "$out/replay.list" 3> "$out/clocks.list"
taskset -c 2 ./procbench --rounds 31 --out "$out" "$out/replay.list" > "$out/runs.tsv"
taskset -c 2 ./procbench --rounds 31 --out "$out" "$out/clocks.list" > "$out/clocks.tsv"
for policy in base huge; do
    cmp "$t/f/pages-default" "$t/f/pages-$policy"
done
