#!/usr/bin/env bash
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Follow-up on the independent implementation that reached main after the prototype.
set -euo pipefail
export LC_ALL=C BUSTER_TOOLCHAIN=path
unset CORPUS QUIET
if [[ $# != 3 ]]; then
    echo "usage: bash check.sh SOURCE_DIRECTORY INPUT_ROOT NEW_DIRECTORY" >&2
    exit 2
fi
root=$(realpath -e -- "$1")
inputs=$(realpath -e -- "$2")
q=$(cd "$(dirname "$0")" && pwd -P)
r=$(cd "$q/../.." && pwd -P)
mkdir -- "$3"
cd -- "$3"
out=$PWD
# Counterpart of the control in the historical measurements.
clang -std=gnu17 -O2 -Wall -Wextra -Werror -DNEGATIVE_CONTROL "$r/thread.c" \
    -o negative -Wl,--wrap=pthread_create -pthread
rc=0
./negative || rc=$?
[[ $rc == 97 ]]
mkdir single
clang -std=gnu17 -O2 -Wall -Wextra -Werror -fno-pie -c "$r/thread.c" -o trap.o
clang -fno-pie "$root/current.s" trap.o -o single/buster-opt -static -Wl,--wrap=pthread_create \
    -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info -Wl,-e,wf_cc_start
nm single/buster-opt > symbols.txt
grep -q -w __wrap_pthread_create symbols.txt
# Only the compiler flags vary. Both arms use the pinned file list, order and clock.
sed '/args\[n++\] = "-O2";/a\
    args[n++] = "--demand-stats";\
    if (getenv("FULL_HEADERS")) args[n++] = "--no-demand";' "$r/compare.c" > compare.c
[[ $(grep -c 'args.*--no-demand' compare.c) == 2 ]]
clang -std=gnu17 -O2 -Wall -Wextra -Werror -I"$root/src" compare.c -o compare
sys=($(pkg-config --cflags freetype2) -isystem "$(clang -print-resource-dir)/include"
     -isystem /usr/include/x86_64-linux-gnu -isystem /usr/include)
for arm in default full wrapped; do
    unset FULL_HEADERS
    driver="$root"
    if [[ $arm == full ]]; then export FULL_HEADERS=1; fi
    if [[ $arm == wrapped ]]; then driver="$out/single"; fi
    for mode in batch obj; do
        dir="$arm-$mode"
        QUIET=1 ./compare "$inputs" "$driver" "$out/run" "$mode" "${sys[@]}" \
            > "$dir.units" 2> "$dir.log" || { tail -5 "$dir.log" >&2; exit 1; }
        if [[ $mode == obj ]]; then cut -f1 "$dir.units" | cmp - <(cut -f1 "$r/inputs.tsv"); fi
        (cd run; find . -name '*.o' -print0 | sort -z | xargs -0 sha256sum) > "$dir.sha256"
        test "$(wc -l < "$dir.sha256")" == 1594
        cmp "$dir.sha256" "default-$mode.sha256"
        if [[ $mode == batch ]]; then
            grep -H '^headers on demand: ' run/*.log > "$arm-stats.txt"
            test "$(wc -l < "$arm-stats.txt")" == 8
        fi
        mv run "$dir"
        echo "$arm $mode matched 1594 objects"
    done
done
cmp default-stats.txt wrapped-stats.txt
cat default-stats.txt full-stats.txt
echo 'PASS all 9564 objects checked, thread trap did not fire'
