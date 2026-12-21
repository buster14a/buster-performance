#!/usr/bin/env bash
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
# Record the host, tool versions, hashes, build identities and lock receipts into OUT.
set -euo pipefail
root=${1:?usage: host-receipt.sh ROOT OUT}
out=${2:?usage: host-receipt.sh ROOT OUT}
mkdir -p "$out"
exec > "$out/identities.txt" 2>&1
printf '## date\n'; date -u +%FT%TZ
printf '## host\n'; uname -srv; cat /proc/cmdline 2>/dev/null || true
printf '## cpu topology\n'; lscpu -p=CPU,CORE,SOCKET,ONLINE
printf '## cpu2\n'
cat /sys/devices/system/cpu/cpu2/topology/thread_siblings_list 2>/dev/null || true
cat /sys/devices/system/cpu/cpu2/cpufreq/scaling_governor 2>/dev/null || true
cat /sys/devices/system/cpu/cpu2/cpufreq/energy_performance_preference 2>/dev/null || true
printf '## thp.defrag\n'; cat /sys/kernel/mm/transparent_hugepage/enabled 2>/dev/null || true
cat /sys/kernel/mm/transparent_hugepage/defrag 2>/dev/null || true
cat /sys/kernel/mm/transparent_hugepage/khugepaged/defrag 2>/dev/null || true
printf '## perf_event_paranoid\n'; cat /proc/sys/kernel/perf_event_paranoid 2>/dev/null || true
printf '## memory\n'; grep -E 'MemTotal|MemAvailable' /proc/meminfo
printf '## affinity\n'; taskset -pc $$ 2>/dev/null || true
printf '## tool versions\n'
{ /usr/bin/gcc --version || true; } | head -1
{ /usr/bin/clang --version || true; } | head -2
{ "$root/tcc/bin/tcc" -v || true; } 2>&1 | head -1
{ "$root/bin/lance" --version || true; } 2>&1 | head -1
{ "$root/bin/cuik" --help || true; } 2>&1 | head -2 | tail -1
printf '## tool hashes\n'
for tool in /usr/bin/gcc /usr/bin/clang "$root/tcc/bin/tcc" "$root/bin/cuik" "$root/bin/lance" "$root/buster/build/buster-wf-cc"; do
    resolved=$(readlink -f "$tool" 2>/dev/null || echo "$tool")
    printf '%s -> ' "$tool"
    sha256sum "$resolved" | cut -d' ' -f1
done
printf '## tool commits and source pins\n'
printf 'buster-source-commit %s\n' "${BUSTER_COMMIT:-unknown}"
printf 'cuik-commit a7677f74e5391dcc7fdedad61468f4f207c9998f\n'
printf 'cuik-submodules NBHM=2a58f06f887a6c7c44adab98815d3c72b655f2e3 mimalloc=f2712f4a8f038a7fb4df2790f4c3b7e3ed9e219b\n'
printf 'lance-commit 57f7747cd6293cc7879cf0f073938a82f767c5a6\n'
printf 'tinycc-commit 43c7708b85681a2fd4451c8a541af4494a8919b2\n'
printf 'lua 5.4.8 archive 4f18ddae154e793e46eeab727c59ef1c0c0c2b744e7b94219710d76f530629ae\n'
printf 'c-testsuite 5c7275656d751de0e68b2d340a95b5681858ed07\n'
printf 'raddebugger 5b0d5f67a46af5fffa52322e95a116dabf393103\n'
printf 'corpus archive ceb39bf938cd7a7469bbb53646c3318d0cbfdac4d37b6d05b183c4fd0b9898c2\n'
printf '## compiler flags\n'
gcc -print-file-name=include
clang -print-resource-dir
pkg-config --cflags freetype2 2>/dev/null || true
printf '## manifests\n'
cat "$root/work/manifest.tsv"
printf '## key input hashes\n'
for file in \
    "$root/inputs/corpus/sqlite/sqlite3.c" \
    "$root/inputs/corpus/sqlite/shell.c" \
    "$root/inputs/corpus/MANIFESTS.sha256" \
    "$root/inputs/lua/src/lua.c" \
    "$root/inputs/c-testsuite/tests/single-exec/00001.c" \
    "$root/inputs/raddebugger/src/raddbg/raddbg_main.c" \
    "$root/inputs/raddebugger/src/radbin/radbin_main.c" \
    "$root/inputs/raddebugger/src/raddbg_server/raddbg_server_main.c" \
    "$root/inputs/raddebugger/src/linker/lnk.c" \
    "$root/inputs/raddebugger/src/metagen/metagen_main.c"; do
    if [ -f "$file" ]; then sha256sum "$file"; fi
done
printf '## scripts\n'
for file in "$root"/scripts/*.sh "$root"/scripts/*.c; do
    [ -f "$file" ] || continue
    sha256sum "$file"
done
printf '## buster build log\n'
cat "$out/buster-build.log" 2>/dev/null || true
