#!/bin/bash
# insn.sh BIN...: user instructions, branch misses and kernel instructions of one compile each, medians of 5
D="$HOME/buster-fast-bench/6008-claude"; cd "$D"; . scripts/corp.sh
for c in sqlite shell radbin lnk lua musl raddbg; do for b in "$@"; do args_for $c "$T/i.o"
( cd "$RUNDIR"; perf stat -x, -r 5 -e instructions:u,branch-misses:u,cycles:u,instructions:k "$D/bin/$b" "${ARGS[@]}" 2>&1 >/dev/null | awk -F, -v n="$c $b" '{s=s" "$3"="$1} END{print n s}' ); done; done
