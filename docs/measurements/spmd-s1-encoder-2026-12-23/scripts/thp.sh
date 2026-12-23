#!/bin/bash
# thp.sh: main's compiler with huge pages and, by nothp.c, without: wall time, user and kernel cycles, page faults
. "$HOME/buster-fast-bench/spmd-s1/corp.sh"; cd "$D" || exit 1
ev=duration_time,cycles:u,cycles:k,page-faults
for r in 1 2 3; do for c in lua one sqlite radbin; do for w in with without; do
  args_for $([ $c = one ] && echo lua || echo $c) $T/m.o; [ $c = one ] && ARGS=(-O2 -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c "$IN/lua/src/lapi.c" -o "$T/m.o")
  pre=(); [ $w = without ] && pre=("$D/nothp")
  (cd $RUNDIR && echo "$c $w $(taskset -c 2 perf stat -r 5 -x, -e $ev "${pre[@]}" "$D/bin/main-0" "${ARGS[@]}" 2>&1 >/dev/null | awk -F, '{printf "%s %s ",$3,$1}')" >> "$D/raw/thp.txt")
done; done; done
