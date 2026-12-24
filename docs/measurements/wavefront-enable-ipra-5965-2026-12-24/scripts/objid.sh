#!/usr/bin/env bash
# objid.sh DRIVER: byte-identical objects, exit status and messages between noipra and ipra on all 7 corpora.
set -euo pipefail
. "$HOME/buster-fast-bench/5965-agy/scripts/corp.sh"
B="$1"
fail=0
one() {
  local c="$1" o="$T/oi_${B}_$c"
  rm -rf "$o"; mkdir -p "$o/noipra" "$o/ipra"
  args_for "$c" "unit.o"; local A=("${ARGS[@]}")
  ( cd "$o/noipra"; set +e; timeout 100 "$ROOT/bin-noipra/$B" "${A[@]}" > .messages 2>&1; echo $? > .status ) &
  local p1=$!
  ( cd "$o/ipra";   set +e; timeout 100 "$ROOT/bin-ipra/$B"   "${A[@]}" > .messages 2>&1; echo $? > .status ) &
  local p2=$!
  wait "$p1" "$p2"
  local s1 s2 n
  s1=$(cat "$o/noipra/.status"); s2=$(cat "$o/ipra/.status")
  n=$(find "$o/ipra" -name '*.o' | wc -l)
  if diff -rq "$o/noipra" "$o/ipra" > /dev/null && [ "$n" -gt 0 ] && [ "$s1" = 0 ] && [ "$s2" = 0 ]; then
    echo "$B $c identical: $n objects, $(LC_ALL=C cat "$o"/ipra/*.o | sha256sum | cut -c1-16), exit $s2"
  else
    echo "$B $c DIFFERS or failed ($n objects, exit $s1/$s2): $(head -c 200 "$o/ipra/.messages")"
    rm -rf "$o"
    return 1
  fi
  rm -rf "$o"
}
pids=()
for c in sqlite shell raddbg radbin lnk lua musl; do
  one "$c" & pids+=($!)
done
for p in "${pids[@]}"; do wait "$p" || fail=1; done
exit "$fail"
