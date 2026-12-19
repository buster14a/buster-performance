#!/bin/bash
set -euo pipefail
root="$HOME/buster-fast-bench/5307-opencode"
work="/dev/shm/5307-opencode/work"
bin="$root/bin"
head_cc="$bin/buster-wf-cc"
base_cc="$bin/buster-wf-cc-base"
echo "=== host $(date -u +%FT%TZ) load=$(cat /proc/loadavg) ==="
ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 8
for wl in lua musl lua-one musl-one; do
  case "$wl" in
    lua) list="$work/lua-list.tsv"; wd="$work/lua"; flagsfile="$work/lua.flags" ;;
    lua-one) list="$work/lua-one-list.tsv"; wd="$work/lua-one"; flagsfile="$work/lua.flags" ;;
    musl) list="$work/musl-list.tsv"; wd="$work/musl"; flagsfile="$work/musl.flags" ;;
    musl-one) list="$work/musl-one-list.tsv"; wd="$work/musl-one"; flagsfile="$work/musl.flags" ;;
  esac
  mapfile -t flags < "$flagsfile"
  "$bin/bench_5307" manual "$list" "$wd" 1 "$base_cc" "$wd/report.bin" -- "${flags[@]}" >/dev/null
  "$bin/bench_5307" manual "$list" "$wd" 1 "$head_cc" "$wd/report.bin" -- "${flags[@]}" >/dev/null
  for round in 1 2 3 4 5; do
    if (( round % 2 )); then order=(base head); else order=(head base); fi
    for arm in "${order[@]}"; do
      cc="$head_cc"; [ "$arm" = base ] && cc="$base_cc"
      out=$("$bin/bench_5307" manual "$list" "$wd" 1 "$cc" "$wd/report.bin" -- "${flags[@]}")
      echo "workload=$wl round=$round arm=$arm $out"
    done
  done
done
echo "=== host end $(date -u +%FT%TZ) load=$(cat /proc/loadavg) ==="
