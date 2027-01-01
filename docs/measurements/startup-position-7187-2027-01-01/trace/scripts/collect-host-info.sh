#!/bin/bash
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Capture static ELF metadata and targeted disassembly of 9700X libc.so.6, ld-linux, and fault-child.
set -euo pipefail
export LC_ALL=C SOURCE_DATE_EPOCH=1700000000
test "$BUSTER_9700X_HELD" = 1

mkdir -p host_info
{
    echo "uname=$(uname -a)"
    echo "glibc=$(getconf GNU_LIBC_VERSION)"
    echo "perf=$(perf --version)"
    echo "pagesize=$(getconf PAGESIZE)"
    echo "randomize_va_space=$(cat /proc/sys/kernel/randomize_va_space)"
    echo "perf_event_paranoid=$(cat /proc/sys/kernel/perf_event_paranoid)"
    echo "kptr_restrict=$(cat /proc/sys/kernel/kptr_restrict)"
    if [[ -r /sys/kernel/debug/fault_around_bytes ]]; then
        echo "fault_around_bytes=$(cat /sys/kernel/debug/fault_around_bytes)"
    else
        echo "fault_around_bytes=unreadable_nonroot"
    fi
    sha256sum /usr/lib/libc.so.6 /usr/lib/ld-linux-x86-64.so.2 tools/fault-child
    pacman -Q glibc linux-lts 2>/dev/null || true
} > host_info/env.txt

readelf -lWS /usr/lib/libc.so.6 > host_info/libc.readelf.txt
readelf -lWS /usr/lib/ld-linux-x86-64.so.2 > host_info/ld.readelf.txt

# Find exact symbols around 0xe6e00 (execve) and 0x12072a (clone/spawni) in libc.so.6
# Note: Arch libc may have dynamic symbols and/or separate symbols; dump both dynsym and targeted disassembly windows
readelf -Ws --dyn-syms /usr/lib/libc.so.6 | grep -E ' (execve|posix_spawn|__spawni|clone|__clone|vfork|__vfork)(@|$)' > host_info/libc.dynsyms.txt || true
nm -D --defined-only /usr/lib/libc.so.6 | sort | awk '
  / (execve|posix_spawn|clone|__clone|vfork|__vfork|__execve)/ { print }
' > host_info/libc.nm.txt || true

# Disassemble exact windows around the observed fault IPs in libc.so.6:
# 1) execve window (0xe6d80 .. 0xe6ec0)
objdump -d -M intel --start-address=0xe6d80 --stop-address=0xe6ec0 /usr/lib/libc.so.6 > host_info/libc.disasm.execve.txt
# 2) clone trampoline window (0x1206a0 .. 0x1207c0)
objdump -d -M intel --start-address=0x1206a0 --stop-address=0x1207c0 /usr/lib/libc.so.6 > host_info/libc.disasm.clone.txt
# 3) posix_spawn / __spawni / __spawni_child: locate via symbol address of posix_spawn
ps_addr=$(nm -D /usr/lib/libc.so.6 | awk '!found && $3 ~ /^posix_spawn(@|@@)/ { print $1; found=1 }')
echo "posix_spawn_addr=0x$ps_addr" >> host_info/env.txt
if [[ -n "$ps_addr" ]]; then
    start=$(( 0x$ps_addr - 0x2000 ))
    stop=$(( 0x$ps_addr + 0x1000 ))
    objdump -d -M intel --start-address="$start" --stop-address="$stop" /usr/lib/libc.so.6 > host_info/libc.disasm.posix_spawn.txt
fi
# Also list all dynsyms inside the 64 KiB fault-around window 0xe0000..0xeffff of libc.so.6
nm -D --defined-only /usr/lib/libc.so.6 | awk '
  { v = strtonum("0x" $1); if (v >= 0xe0000 && v < 0xf0000) print }
' | sort > host_info/libc.window_0xe0000.dynsyms.txt

# Check if debuginfod / separate debuginfo or source lines exist locally for libc
ls -la /usr/lib/debug/usr/lib/libc.so.6* 2>/dev/null > host_info/debuginfo.txt || echo "none" > host_info/debuginfo.txt
echo "HOST_INFO_OK"
