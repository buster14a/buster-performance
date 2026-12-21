#!/bin/bash
set -euo pipefail
ROOT="$HOME/buster-fast-bench/5746-opencode-deepseek-max"
D="$ROOT/copies8"
rm -rf "$D"; mkdir -p "$D"
arms=(today ipra none cut most)
pads=(0 16 1040)
for ai in 0 1 2 3 4; do
  for pi in 0 1 2; do
    for ci in 0 1 2 3; do
      p="a${ai}-p${pi}-c${ci}"
      cp --reflink=never "$ROOT/bin2/buster-wf-cc-${arms[$ai]}-p${pads[$pi]}" "$D/$p"
      chmod 755 "$D/$p"
    done
  done
done
sync
for i in 1 2 3 4; do
  "$ROOT/bin/collapse" "$D"/* > "$ROOT/collapse8.log" 2>&1 || true
  nbad=$(grep -c 'rc=0 ok' "$ROOT/collapse8.log" || true)
  echo "pass $i ok=$nbad total=$(ls "$D" | wc -l)"
  [ "$nbad" -eq 60 ] && break
  sleep 1
done
