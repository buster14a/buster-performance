#!/bin/bash
# Record first-touch addresses separately from the wall-time campaign.
set -euo pipefail
cd "$(dirname "$0")"
bin=$PWD/${1:?compiler binary}
tag=${2:?output name}
out=$PWD/results/faults-$tag
mkdir -p "$out/cache"
export XDG_CACHE_HOME=$out/cache LC_ALL=C
unset BUSTER_ARENA_POOL BUSTER_HUGE_PAGES BUSTER_EXIT_HELPER
taskset -c 2 "$bin" -static hello.c -o "$out/hello"
[[ $("$out/hello") == hello ]]
printf 'fault-static|cpus=2|%s -static %s/hello.c -o %s/hello\n' "$bin" "$PWD" "$out" > "$out/replay.list"
taskset -c 2 perf record -q -e page-faults -c 1 -d -o "$out/faults.data" -- ./procbench --rounds 20 --out "$out" "$out/replay.list" > "$out/runs.tsv"
perf script -i "$out/faults.data" -F comm,pid,event,addr,ip,sym,dso | gzip -c > "$out/samples.gz"
