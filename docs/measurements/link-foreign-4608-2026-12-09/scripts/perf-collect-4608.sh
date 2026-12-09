#!/bin/bash
set -euo pipefail
wl=$1
repeat=${2:-5}
D=$HOME/buster-fast-bench/4608-antigravity
OUT=$D/results/perf
SHM=/dev/shm/4608-antigravity/perf_$wl
mkdir -p "$OUT" "$SHM"
trap 'rm -rf "$SHM"' EXIT

line=$(grep -P "^cur\t" "$D/lists/${wl}.mt.list")
IFS=$'\t' read -r -a f <<< "$line"
cwd=${f[2]}
raw=("${f[@]:3}")
args=()
skip=0
for a in "${raw[@]}"; do
  if [ "$skip" = 1 ]; then
    args+=("$SHM/out.elf")
    skip=0
  elif [ "$a" = "-o" ]; then
    args+=("-o")
    skip=1
  else
    args+=("$a")
  fi
done

cd "$cwd"
"${args[@]}" > /dev/null 2>&1
perf stat -r "$repeat" -o "$OUT/${wl}.cur.mt.stat.txt" -- "${args[@]}" > /dev/null 2>&1
rm -f "$SHM/perf.data"*
perf record -q -F 20000 -g -o "$SHM/perf.data" -- "${args[@]}" > /dev/null 2>&1
perf report -i "$SHM/perf.data" --no-children -g none --sort symbol --percent-limit 0.4 --stdio 2>/dev/null | grep -v '^$' > "$OUT/${wl}.cur.mt.symbols.txt"
perf report -i "$SHM/perf.data" --no-children -g none --sort symbol,srcline --percent-limit 0.3 --stdio 2>/dev/null | grep -v '^$' > "$OUT/${wl}.cur.mt.lines.txt"
rm -f "$SHM/perf.data"* "$SHM/out.elf"
