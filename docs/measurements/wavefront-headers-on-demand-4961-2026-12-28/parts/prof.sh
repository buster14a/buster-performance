#!/usr/bin/env bash
# prof.sh RUNS ARM...: user cycles by function, sampled over RUNS cold compiles of each corpus and arm, the three placements in turn
cd /dev/shm/claude-4961-loo || exit 1; N=$1; shift; mkdir -p prof out3; cd out3
for c in sqlite3 shell raddbg lua33; do mapfile -d '' -t FL < ../args/$c.flags; mapfile -d '' -t U < ../args/$c.units; D=$(cat ../args/$c.cwd 2>/dev/null); n=$N; [ $c = raddbg ] && n=$((N / 4))
  for a in "$@"; do ( [ -n "$D" ] && cd "$D"; perf record -q -e cycles:u -c 100003 -o /dev/shm/claude-4961-loo/prof/$c.$a.data -- taskset -c 2 bash -c 'n=$1; shift; b=$1; shift; for ((i = 0; i < n; i++)); do for p in 0 1056 2112; do $b.$p "$@"; done; done' _ $n /dev/shm/claude-4961-loo/bin/$a "${FL[@]}" "${U[@]}" > /dev/null 2>&1 ); done; done
