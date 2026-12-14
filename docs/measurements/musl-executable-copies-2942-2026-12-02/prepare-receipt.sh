#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
for variant in base2 fin finoff; do
    printf '%s\n' "--- $variant"
    git -C "$variant" rev-parse HEAD
    sha256sum "$variant/build/compiler"
    readelf -SW "$variant/build/compiler" | awk '$2 ~ /^\.text/ {print $2,$4,$6}'
    readelf -sW "$variant/build/compiler" | awk '$8 == "file_cache_count_miss" {print $8,$2,$3}'
done
printf '%s\n' '--- runtime'
uname -a
perf version
pacman -Q glibc binutils linux-lts perf
for f in /sys/devices/cpu/format/{event,umask} /sys/devices/system/cpu/cpu{2,4}/cpufreq/scaling_governor /sys/devices/system/cpu/online; do
    printf '%s: ' "$f"
    cat "$f"
done
printf '%s\n' '--- inputs'
sha256sum patches/*.patch scripts/musl-common.sh scripts/tools/*.c
