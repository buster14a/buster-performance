#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
here=$PWD
out=$here/results/"${1:?campaign}"
scratch=/tmp/buster-2546-6b13fa4b/"$1"
export LC_ALL=C
unset BUSTER_ARENA_POOL BUSTER_HUGE_PAGES BUSTER_EXIT_HELPER
mkdir -p "$out" "$scratch" "$scratch/cache-base" "$scratch/cache-head"
context()
{
    date -u +%FT%TZ
    cat /proc/loadavg
    ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -10 || true
    head -1 /var/lib/buster-9700x/owner
}
context > "$out/before.txt"
trap 'context > "$out/after.txt"' EXIT
cp hello.c hello-printf.c "$scratch"
sha256sum base "$2" "$scratch"/*.c > "$out/sha256.txt"
uname -r > "$out/host.txt"
getconf GNU_LIBC_VERSION >> "$out/host.txt"
cat /sys/kernel/mm/transparent_hugepage/enabled >> "$out/host.txt"
one='cpus=2,events=cycles-u+cycles-k+instructions-u+instructions-k'
for fixture in puts printf; do
    if [[ $fixture == puts ]]; then
        source=$scratch/hello.c
        expected=hello
    else
        source=$scratch/hello-printf.c
        expected='hello, world'
    fi
    for kind in static dynamic static-pie; do
        options=()
        if [[ $kind != dynamic ]]; then options+=("-$kind"); fi
        for version in base head; do
            compiler=$here/base; if [[ $version == head ]]; then compiler=$here/$2; fi
            cache=$scratch/cache-$version
            for output in "$scratch/$fixture-$kind-$version" "$scratch/ts-$fixture-$kind-$version"; do
                XDG_CACHE_HOME=$cache taskset -c 2 "$compiler" "${options[@]}" "$source" -o "$output"
                [[ $(taskset -c 2 timeout 5 "$output") == "$expected" ]]
            done
        done
        cmp "$scratch/$fixture-$kind-base" "$scratch/$fixture-$kind-head"
        sha256sum "$scratch/$fixture-$kind-base" "$scratch/$fixture-$kind-head" >> "$out/output-hashes.txt"
    done
done
: > "$out/replay.list"
for fixture in puts printf; do
    source=$scratch/hello.c
    if [[ $fixture == printf ]]; then source=$scratch/hello-printf.c; fi
    for kind in static dynamic static-pie; do
        option=
        if [[ $kind != dynamic ]]; then option="-$kind "; fi
        for mode in wall stages; do
            for version in base head; do
                compiler=$here/base; if [[ $version == head ]]; then compiler=$here/$2; fi
                cache=$scratch/cache-$version
                vars="var=XDG_CACHE_HOME=$cache"
                if [[ $mode == wall ]]; then
                    echo "$fixture-$kind-$version|$one,$vars,warmups=1|$compiler $option$source -o $scratch/$fixture-$kind-$version"
                else
                    echo "ts-$fixture-$kind-$version|$one,$vars,capture|$compiler --time-stages $option$source -o $scratch/ts-$fixture-$kind-$version"
                fi
            done
        done
    done
done > "$out/replay.list"
taskset -c 2 ./procbench --rounds 48 --out "$out" "$out/replay.list" > "$out/runs.tsv"
for fixture in puts printf; do
    for kind in static dynamic static-pie; do
        cmp "$scratch/$fixture-$kind-base" "$scratch/$fixture-$kind-head"
        cmp "$scratch/ts-$fixture-$kind-base" "$scratch/ts-$fixture-$kind-head"
    done
done
