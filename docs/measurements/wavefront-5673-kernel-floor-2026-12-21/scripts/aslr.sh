#!/usr/bin/env bash
# One corpus with address randomisation off (setarch -R), so three runs share addresses: system calls with call
# stacks, page faults with addresses, and smaps as the compile leaves (buster#5673). Run under the lock.
# usage: aslr.sh CORPUS
set -uo pipefail
W=$HOME/buster-fast-bench/5673-claude
C=$1
OUT=/dev/shm/5673/$C; mkdir -p "$OUT"; . "$W/corp.sh"; args_for "$C"
RES=$W/res/$C; mkdir -p "$RES"
CC=$W/bin/buster-wf-cc
cd "$RUNDIR"
"$CC" "${ARGS[@]}" || exit 1
setarch -R strace -f -k -o "$RES/aslr_strace_k.txt" "$CC" "${ARGS[@]}" || exit 1
setarch -R taskset -c 2 perf record -q -e page-faults -c 1 -d -g -o /dev/shm/5673/pf.data -- "$CC" "${ARGS[@]}" || exit 1
perf script -i /dev/shm/5673/pf.data -F addr,ip,sym 2>/dev/null > "$RES/aslr_pf.txt"
rm -f /dev/shm/5673/pf.data
setarch -R strace -f -o /dev/null -e trace=exit_group -e inject=exit_group:delay_enter=2000000 "$CC" "${ARGS[@]}" &
sleep 1
pid=$(pgrep -x buster-wf-cc | head -1)
cat "/proc/$pid/smaps" > "$RES/aslr_smaps.txt"
wait
setarch -R strace -f -o /dev/null -e trace=exit_group -e inject=exit_group:delay_enter=2000000 "$W/bin/thpoff" "$CC" "${ARGS[@]}" &
sleep 1
pid=$(pgrep -x buster-wf-cc | head -1)
cat "/proc/$pid/smaps" > "$RES/aslr_smaps_thpoff.txt"
wait
# the source line of every system call's call site
grep -h -A1 -E '^[0-9]+ +[a-z_0-9]+\(' "$RES/aslr_strace_k.txt" | grep -o '\[0x[0-9a-f]*\]' | tr -d '[]' | sort -u > /dev/shm/5673/sites.txt
ADDR2LINE=$(dirname "$(readlink -f ~/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang)")/llvm-addr2line
[ -x "$ADDR2LINE" ] || ADDR2LINE=addr2line
# setarch -R loads a static non-PIE at its link address, so the logged addresses are file addresses + 0x400000 base
"$ADDR2LINE" -f -i -a -e "$CC" $(sed 's/^0x//; s/^/0x/' /dev/shm/5673/sites.txt | awk '{printf "0x%x\n", strtonum($1) + 0x400000}') > "$RES/aslr_sites.txt" 2>&1
