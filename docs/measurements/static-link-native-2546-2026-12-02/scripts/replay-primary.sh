#!/bin/bash
# Replay the hello-world subset of the original whole-build campaign.
set -euo pipefail
cd "$(dirname "$0")"
here=$PWD
revision=${1:?compiler checkout}
mode=${2:?prepare, fixed, clocks, or warm}
run=${3:-1}
c=$here/$revision/build/compiler
t=/tmp/buster-2546-6b106be2/$revision
out=$here/results/$revision/$mode-$run
export XDG_CACHE_HOME=$t/cache
export LC_ALL=C
unset BUSTER_ARENA_POOL BUSTER_HUGE_PAGES BUSTER_EXIT_HELPER
mkdir -p "$out" "$t/f" "$t/cache" "$t/bl" "$t/cache-bench"
cp hello.c empty.c "$t/f"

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
case "$mode" in
    prepare)
        cc -O2 -Wall -Wextra procbench.c -o procbench
        git -C "$revision" rev-parse HEAD
        sha256sum "$c" hello.c empty.c procbench.c
        uname -r
        getconf GNU_LIBC_VERSION
        cat /sys/kernel/mm/transparent_hugepage/enabled
        for flag in dynamic static static-pie; do
            options=()
            if [[ $flag != dynamic ]]; then options+=("-$flag"); fi
            taskset -c 2 "$c" "${options[@]}" "$t/f/hello.c" -o "$t/f/smoke-$flag"
            [[ $(taskset -c 2 timeout 5 "$t/f/smoke-$flag") == hello ]]
            stat -c '%n %s bytes' "$t/f/smoke-$flag"
            sha256sum "$t/f/smoke-$flag"
        done
        find "$t/cache" -type f -printf '%p %s bytes\n'
        ;;
    primary)
        bash ./replay-primary.sh "$revision" prepare "$run"
        source <(sed -n '/^one_kept=\$one$/,/^one=\$one_kept$/p' lists.sh | sed 's@> lists/fixed.list@> "$out/replay.list"@')
        {
            echo "ts-hello-dyn|$one,capture|$c --time-stages $t/f/hello.c -o $t/f/ts-hello-dyn"
            echo "ts-hello-static|$one,capture|$c --time-stages -static $t/f/hello.c -o $t/f/ts-hello-static"
        } >> "$out/replay.list"
        taskset -c 2 ./procbench --rounds 31 --out "$out" "$out/replay.list" > "$out/runs.tsv"
        ;;
    fixed)
        # Execute only the fixed-list generator, with this revision's paths and the same options.
        source <(sed -n '/^one_kept=\$one$/,/^one=\$one_kept$/p' lists.sh | sed 's@> lists/fixed.list@> "$out/replay.list"@')
        taskset -c 2 ./procbench --rounds 31 --out "$out" "$out/replay.list" > "$out/runs.tsv"
        ;;
    clocks)
        one+=,capture
        {
            echo "ts-hello-dyn|$one|$c --time-stages $t/f/hello.c -o $t/f/ts-hello-dyn"
            echo "ts-hello-static|$one|$c --time-stages -static $t/f/hello.c -o $t/f/ts-hello-static"
        } > "$out/replay.list"
        taskset -c 2 ./procbench --rounds 11 --out "$out" "$out/replay.list" > "$out/runs.tsv"
        ;;
    warm)
        "$c" benchmark-link --only direct --kinds dynamic,static --cpus 2 --directory "$t/bl" --cache "$t/cache-bench" > "$out/direct.txt" 2>&1
        ;;
    *)
        echo "unknown run: $mode" >&2
        exit 1
        ;;
esac
