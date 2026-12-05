#!/bin/bash
# Locate the binder and writer's address samples between the clock's own getrusage calls.
set -euo pipefail
cd "$(dirname "$0")"
bin=$PWD/${1:?compiler binary}
tag=${2:?capture label}
out=$PWD/results/stage-faults-$tag
mkdir -p "$out/cache"
export XDG_CACHE_HOME=$out/cache LC_ALL=C
unset BUSTER_ARENA_POOL BUSTER_HUGE_PAGES BUSTER_EXIT_HELPER
taskset -c 2 "$bin" -static hello.c -o "$out/hello"
[[ $("$out/hello") == hello ]]
export out bin
taskset -c 2 perf record -q --clockid realtime -e page-faults -c 1 -d -o "$out/faults.data" -- bash -c '
    set -eu
    for i in {1..10}; do
        strace -ff -qq -ttt -v --seccomp-bpf -e trace=getrusage -o "$out/trace-$i" "$bin" --time-stages -static hello.c -o "$out/hello" 2>"$out/clock-$i"
    done'
perf script --ns -i "$out/faults.data" -F comm,pid,time,event,addr,ip,sym,dso | gzip -c > "$out/samples.gz"
