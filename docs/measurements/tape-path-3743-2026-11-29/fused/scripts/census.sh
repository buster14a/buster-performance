#!/bin/bash
# census.sh: resident pages per arena span and the kernel's base and huge pages, one compile
W=$(cd "$(dirname "$0")" && pwd); cd "$W"
./run.sh census -o /dev/shm/3743-int-census.o 2>&1 | grep -E "^span|^vma|^arena|^spans|^status"
rm -f /dev/shm/3743-int-census.o
grep -E "thp_fault_alloc|thp_fault_fallback " /proc/vmstat; cat /sys/kernel/mm/transparent_hugepage/enabled /sys/kernel/mm/transparent_hugepage/defrag
