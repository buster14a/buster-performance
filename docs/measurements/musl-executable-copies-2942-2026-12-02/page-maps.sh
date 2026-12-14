#!/bin/bash
# Diagnostic only. Delay exit so smaps can be read from the compiler itself.
set -euo pipefail
export LC_ALL=C
cd "$(dirname "$0")"
source scripts/musl-common.sh
[[ ${BUSTER_9700X_HELD:-} == 1 && $(uname -n) == benchpress ]]
out=$PWD/raw/$1
mkdir "$out"
exec > "$out/run.log" 2>&1
scratch=$(mktemp -d /dev/shm/buster-2942-maps.XXXXXXXX)
trap 'rm -f "$scratch/unit.o" "$scratch/diag.compiler"; rmdir "$scratch"' EXIT
host_state()
{
    date -u
    cat /proc/loadavg
    ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -10 || true
    cat /var/lib/buster-9700x/owner
}
host_state > "$out/host.txt"
cc -std=c17 -Wall -Wextra -Werror -O2 scripts/tools/collapse.c -o collapse
cc -std=c17 -Wall -Wextra -Werror -O2 page-pmds.c -o page-pmds
mkdir -p copies
if [[ ${2:-btrfs} == tmpfs ]]; then
    compiler=$scratch/diag.compiler
    cp --reflink=never -p base2/build/compiler "$compiler"
    cat /sys/kernel/mm/transparent_hugepage/shmem_enabled > "$out/shmem-enabled.txt"
else
    mkdir "copies/$1"
    compiler=$PWD/copies/$1/diag.compiler
    cp --reflink=auto -p base2/build/compiler "$compiler"
fi
sync "$compiler"
sha256sum "$compiler" > "$out/compiler.sha256"
findmnt -no TARGET,FSTYPE,OPTIONS --target "$compiler" > "$out/filesystem.txt"
readelf -lW "$compiler" > "$out/segments.txt"
readelf -SW "$compiler" > "$out/sections.txt"
if [[ ${2:-btrfs} == btrfs ]]; then
    ./page-residency evict "$compiler" > "$out/residency-fresh.tsv"
fi

source ./mapping-functions.sh
capture_maps fresh "$compiler"
capture_maps warmed "$compiler"
collapse_ranges "$compiler" "$out/segments.txt" > "$out/collapse-ranges.txt"
capture_maps collapsed "$compiler"
cmp "$out/fresh.sha256" "$out/collapsed.sha256"
host_state >> "$out/host.txt"
