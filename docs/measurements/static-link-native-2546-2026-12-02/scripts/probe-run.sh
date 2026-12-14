#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
here=$PWD
out=$here/results/probe/arena-prefix
t=/tmp/buster-2546-6b106be2/probe
export LC_ALL=C
unset BUSTER_ARENA_POOL BUSTER_HUGE_PAGES BUSTER_EXIT_HELPER BUSTER_LINK_PAGE_PROBE
mkdir -p "$out" "$t" "$t/cache-head" "$t/cache-probe"
context()
{
    date -u +%FT%TZ
    cat /proc/loadavg
    ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -10 || true
    head -1 /var/lib/buster-9700x/owner
}
context > "$out/before.txt"
trap 'context > "$out/after.txt"' EXIT
cp hello.c "$t/hello.c"
sha256sum head/build/compiler probe/build/compiler "$t/hello.c"
for revision in head probe; do
    c=$here/$revision/build/compiler
    for flag in dynamic static static-pie; do
        options=()
        if [[ $flag != dynamic ]]; then options+=("-$flag"); fi
        XDG_CACHE_HOME=$t/cache-$revision taskset -c 2 "$c" "${options[@]}" "$t/hello.c" -o "$t/prime-$revision-$flag"
        [[ $(taskset -c 2 timeout 5 "$t/prime-$revision-$flag") == hello ]]
    done
done
one='cpus=2,events=cycles-u+cycles-k+instructions-u+instructions-k'
for mode in head control bind output all; do
    revision=probe
    if [[ $mode == head ]]; then revision=head; fi
    c=$here/$revision/build/compiler
    vars="var=XDG_CACHE_HOME=$t/cache-$revision,var=BUSTER_LINK_PAGE_PROBE=$mode"
    printf '%s|%s|%s -static %s -o %s\n' "static-$mode" "$one,$vars,warmups=1" "$c" "$t/hello.c" "$t/sample-static-$mode"
    printf '%s|%s|%s --time-stages -static %s -o %s\n' "ts-static-$mode" "$one,$vars,capture" "$c" "$t/hello.c" "$t/sample-ts-static-$mode"
done > "$out/replay.list"
taskset -c 2 ./procbench --rounds 41 --out "$out" "$out/replay.list" > "$out/runs.tsv"
for mode in control bind output all; do
    cmp "$t/sample-static-head" "$t/sample-static-$mode"
    cmp "$t/sample-ts-static-head" "$t/sample-ts-static-$mode"
done
