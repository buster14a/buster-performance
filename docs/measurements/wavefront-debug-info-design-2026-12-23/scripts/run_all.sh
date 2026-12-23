#!/usr/bin/env bash
# Runs every check of this record and writes its output to ../results/.
#   run_all.sh BUSTER_CHECKOUT      with BUSTER_CHECKOUT/build/buster-ld built (BUSTER_TOOLCHAIN=path ./build.sh --config Release)
# Needs clang, lld and LLVM's tools 23, gdb, lldb, binutils, elfutils, valgrind, perf, and a CPU with AVX-512 VBMI2.
# WFDBG_SQLITE names a local sqlite3.c (3.53.2); without it the scripts download the release. About 8 minutes on 4 CPUs,
# nearly all of it stepping the prototypes one instruction at a time.
set -euo pipefail
buster=$(realpath "$1")
cd "$(dirname "$0")"
results=$(realpath -m ../results)
mkdir -p "$results"
py() { python3 -I -B "$@"; }
{
    date -u '+%Y-%m-%d %H:%M UTC'
    echo "buster $(git -C "$buster" log -1 --format='%H %cI')"
    uname -sr
    grep -m1 'model name' /proc/cpuinfo | sed 's/.*: //'
    for tool in clang ld.lld gdb lldb valgrind readelf eu-readelf; do "$tool" --version | head -1; done
    sha256sum "$buster/build/buster-ld" | sed "s|$buster/||"
} > "$results/provenance.txt"
py census.py > "$results/census.txt"
py positions.py > "$results/positions.txt"
py stepping.py > "$results/stepping.txt"
py layout.py "$buster/build/buster-ld" > "$results/layout.txt"
py structures.py > "$results/structures.txt"
py every_instruction.py > "$results/every-instruction.txt"
py readers.py > "$results/readers.txt"
py dropped.py > "$results/dropped.txt"
py engine.py "$buster" > "$results/engine.txt"
jobs=()
py entries.py > "$results/entries.txt" &
jobs+=($!)
for name in design wide-windows folded-reads; do
    py rows.py $name > "$results/rows-$name.txt" &
    jobs+=($!)
done
for job in "${jobs[@]}"; do wait "$job"; done
# temporary directories have random names
sed -i -E 's|/tmp/wfdbg-[a-z0-9_]+|WORK|g' "$results"/*.txt
py budget.py > "$results/budget.txt"
