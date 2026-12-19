#!/bin/bash
set -euo pipefail
workload="$1"
root="$HOME/buster-fast-bench/5307-opencode"
work="/dev/shm/5307-opencode/work"
bin="$root/bin"
cc="$bin/buster-wf-cc"
case "$workload" in
  lua) list="$work/lua-list.tsv"; wd="$work/lua"; flagsfile="$work/lua.flags" ;;
  lua-one) list="$work/lua-one-list.tsv"; wd="$work/lua-one"; flagsfile="$work/lua.flags" ;;
  musl) list="$work/musl-list.tsv"; wd="$work/musl"; flagsfile="$work/musl.flags" ;;
  musl-one) list="$work/musl-one-list.tsv"; wd="$work/musl-one"; flagsfile="$work/musl.flags" ;;
  *) echo bad workload >&2; exit 2 ;;
esac
mapfile -t flags < "$flagsfile"
echo "=== host $(date -u +%FT%TZ) load=$(cat /proc/loadavg) ==="
ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 8
for arm in manifest edge manual; do
  "$bin/bench_5307" "$arm" "$list" "$wd" 1 "$cc" "$wd/report.bin" -- "${flags[@]}" >/dev/null
done
for round in 1 2 3 4 5; do
  case $((round % 3)) in
    0) order=(manifest edge manual) ;;
    1) order=(edge manual manifest) ;;
    2) order=(manual manifest edge) ;;
  esac
  for arm in "${order[@]}"; do
    out=$("$bin/bench_5307" "$arm" "$list" "$wd" 1 "$cc" "$wd/report.bin" -- "${flags[@]}")
    echo "round=$round arm=$arm $out"
  done
done
echo "=== host end $(date -u +%FT%TZ) load=$(cat /proc/loadavg) ==="
