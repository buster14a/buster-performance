#!/usr/bin/env bash
# objid.sh DRIVER [ARGS...]: every corpus's objects, exit status and messages from base's and head's DRIVER must be byte-identical.
. "$HOME/buster-fast-bench/5827-claude/scripts/corp.sh"
B="$1"; shift; X=("$@")
one() { c=$1; o="$T/oi_$c"; rm -rf "$o"; mkdir -p "$o"
  for b in base head; do
    mkdir -p "$o/$b"; args_for "$c" "unit.o"; A=("${ARGS[@]}")
    if [ $c = musl ] || [ $c = lua ]; then :; fi
    ( cd "$o/$b"; timeout 100 "$ROOT/bin-$b/$B" "${X[@]}" "${A[@]}" > .messages 2>&1; echo $? > .status )
  done
  n=$(find "$o/head" -name '*.o' | wc -l)
  if diff -rq "$o/base" "$o/head" > /dev/null && [ "$n" -gt 0 ]; then echo "$B $c identical: $n objects, $(cat "$o"/head/*.o | sha256sum | cut -c1-16), exit $(cat "$o/head/.status")"; else echo "$B $c DIFFERS or empty ($n objects, exit $(cat "$o/base/.status") $(cat "$o/head/.status")): $(head -c 200 "$o/head/.messages")"; fi
  rm -rf "$o"; }
for c in sqlite shell raddbg radbin lnk lua musl; do one $c & done; wait
