#!/bin/bash
# After the first run's end: Lua's job again, its source list on one line (the first run's today.N and todayc.N lists
# broke at the list's newlines: each ran `compiler ... lapi.c` alone and failed).
cd "$(dirname "$0")/.."
until grep -q 'run-done' run.log 2>/dev/null; do sleep 10; done
mv results/link/lua results/link/lua-broken-lists
scripts/link-job2.sh lua ${ROUNDS:-11}
echo rerun-done
