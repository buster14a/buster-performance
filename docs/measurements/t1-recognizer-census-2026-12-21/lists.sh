#!/usr/bin/env bash
# Builds the unit lists for the T1.1 census: musl (wf_gates' selection: x86_64 overrides first, basename-deduplicated,
# src/complex excluded) and Lua's 33 units.
set -euo pipefail
in=$1; out=$2
m=$in/corpus/libc/musl/src
: > "$out/musl.list"
declare -A seen
for pass in arch gen; do
  for d in $(ls "$m" | sort); do
    [ "$d" = complex ] && continue
    if [ $pass = arch ]; then dir=$m/$d/x86_64; else dir=$m/$d; fi
    [ -d "$dir" ] || continue
    for f in $(ls "$dir" | grep '\.c$' | sort); do
      [ -n "${seen[$f]:-}" ] && continue
      seen[$f]=1; echo "$dir/$f" >> "$out/musl.list"
    done
  done
done
ls "$in"/lua/src/*.c | sort > "$out/lua.list"
wc -l "$out"/*.list
