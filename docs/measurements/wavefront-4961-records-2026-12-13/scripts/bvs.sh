#!/usr/bin/env bash
# usage: bvs.sh CC OUT SET  -- SET = musl or syn: each unit alone, then pooled batches in given, reverse and shuffled
# order (shuf --random-source=<(yes 4961)); prints, per order, how many objects differ from the unit alone, and the
# pool's counts. (The record wf-4961-takeover-2026-12-13's scripts/bvs.sh, with this record's directory.)
set -uo pipefail
cc="$1"; out="$2"; set_="$3"; W=$HOME/buster-fast-bench/4961-records-claude
C=/var/lib/buster-9700x/corpora/preprocessor-391e729af658; M=$C/libc/musl
if [ "$set_" = musl ]; then
  FL="-w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 -I$M/arch/x86_64 -I$M/arch/generic -I$C/musl-generated/obj/src/internal -I$M/src/include -I$M/src/internal -I$C/musl-generated/obj/include -I$M/include"
  cp "$W/musl.files" "$out.given"
else
  SY=$HOME/buster-fast-bench/wf-vs-tape-agy/synth/syn_headers_200
  FL="-w -I$SY/inc"
  ls "$SY"/*.c > "$out.given"
fi
tac "$out.given" > "$out.rev"
shuf --random-source=<(yes 4961) "$out.given" > "$out.shuf"
rm -rf "$out"; mkdir -p "$out/single" "$out/given" "$out/rev" "$out/shuf"
(cd "$out/single" && for f in $(cat "$out.given"); do "$cc" -c $FL "$f" || echo "single failed $f"; done)
for o in given rev shuf; do
  (cd "$out/$o" && "$cc" -c $FL --preamble-stats $(cat "$out.$o") 2> stats.txt)
  n=0; d=""
  for f in $(cat "$out.given"); do b=$(basename "$f" .c).o; if ! cmp -s "$out/single/$b" "$out/$o/$b"; then n=$((n+1)); d="$d $(basename "$f")"; fi; done
  echo "$set_ $o: $n of $(wc -l < "$out.given") differ from alone:$d | $(head -1 "$out/$o/stats.txt")"
done
rm -rf "$out"
