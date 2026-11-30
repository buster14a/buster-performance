#!/bin/bash
# buster#3776: probes.c by --tier1 -c and --tier1 --tier1-schedule=post -c at znver5 and x86-64-v4, from base and head.
# Usage: probes.sh BASE_COMPILER HEAD_COMPILER OUT
set -u
here=$(cd "$(dirname "$0")" && pwd)
base=$1
head=$2
out=$3
mkdir -p "$out"
for march in znver5 x86-64-v4; do
    for schedule in default post; do
        flags=(--tier1 -fno-asynchronous-unwind-tables -march=$march)
        [ "$schedule" = post ] && flags+=(--tier1-schedule=post)
        "$base" "${flags[@]}" -c -o "$out/base-$march-$schedule.o" "$here/probes.c" || echo "FAILED base $march $schedule"
        "$head" "${flags[@]}" -c -o "$out/head-$march-$schedule.o" "$here/probes.c" || echo "FAILED head $march $schedule"
        folded=$(objdump -d --no-show-raw-insn "$out/head-$march-$schedule.o" | grep -c -E 'vcvtusi2s[sd]l +[^%]*\(')
        if cmp -s "$out/base-$march-$schedule.o" "$out/head-$march-$schedule.o"; then same=identical; else same=different; fi
        echo "$march $schedule: base and head $same; $folded conversions from a dword in memory"
    done
done
