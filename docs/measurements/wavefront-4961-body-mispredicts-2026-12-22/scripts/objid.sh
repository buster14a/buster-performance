#!/usr/bin/env bash
# benchpress side: objid.sh A B: every corpus's objects from the shipped drivers of two builds must be byte-identical.
D="$HOME/buster-fast-bench/4961-ceiling-claude"; cd "$D"; . scripts/corp.sh
one() { c=$1
  for b in $A $B; do
    if [ $c = lua ] || [ $c = musl ]; then args_for $c; d="$T/oi_${c}_$b"; rm -rf "$d"; mkdir -p "$d"; (cd "$d"; "$D/bin-$b/buster-wf-cc" "${ARGS[@]}" >/dev/null 2>&1; echo $? > .st)
    else args_for $c "$T/oi_${c}_$b.o"; "$D/bin-$b/buster-wf-cc" "${ARGS[@]}" >/dev/null 2>&1; echo $? > "$T/oi_${c}_$b.st"; fi
  done
  if [ $c = lua ] || [ $c = musl ]; then diff -rq "$T/oi_${c}_$A" "$T/oi_${c}_$B" >/dev/null && echo "$c identical, $(find "$T/oi_${c}_$B" -name '*.o' | wc -l) objects, exit $(cat "$T/oi_${c}_$B/.st")" || echo "$c DIFFERS"
  else cmp -s "$T/oi_${c}_$A.o" "$T/oi_${c}_$B.o" && echo "$c identical, $(stat -c %s "$T/oi_${c}_$B.o") bytes, exit $(cat "$T/oi_${c}_$B.st")" || echo "$c DIFFERS"; fi
  rm -rf "$T"/oi_${c}_*; }
A=$1 B=$2; for c in sqlite shell raddbg radbin lnk lua musl; do one $c & done; wait
