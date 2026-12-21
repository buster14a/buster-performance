#!/usr/bin/env bash
set -uo pipefail
W=$HOME/buster-fast-bench/5723-opencode-deepseek
RES=$W/res/cost2; mkdir -p "$RES" "$W/probe/refuse"
echo "=== mounts"
findmnt -no TARGET,FSTYPE,OPTIONS / /home /tmp /dev/shm /run /dev 2>/dev/null || true
echo "=== dirty fresh file: repeated one-ask processes in immediate succession"
for i in 1 2 3 4; do
  cat "$W/bin/buster-wf-cc-thpA" > "$W/probe/refuse/d$i"
done
for i in 1 2 3 4; do
  echo -n "d$i first-ask: "
  "$W/bin/madvise_cost" -a 1 "$W/probe/refuse/d$i" || true
  echo -n "d$i second-ask: "
  "$W/bin/madvise_cost" -a 1 "$W/probe/refuse/d$i" || true
done
sync
echo "=== after sync"
for i in 1 2 3 4; do
  echo -n "d$i after-sync: "
  "$W/bin/madvise_cost" -a 1 "$W/probe/refuse/d$i" || true
done
echo "=== tmpfs and other mounts"
for dest in /tmp/5723ref /dev/shm/5723ref /run/5723ref; do
  rm -f "$dest"; if cat "$W/bin/buster-wf-cc-thpA" > "$dest" 2>/dev/null; then
    sync
    echo -n "$dest touch: "
    "$W/bin/madvise_cost" -t -a 1 "$dest" || true
    rm -f "$dest"
  else echo "$dest not writable"; fi
done
echo "=== file opened writable mapping? not applicable"
