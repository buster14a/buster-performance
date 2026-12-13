#!/usr/bin/env bash
# usage: bvs.sh CC OUT  -- each musl unit alone, then batches in given, reverse and shuffled order; per order, how many
# objects differ from the unit alone
set -uo pipefail
cc="$1"; out="$2"; W=$HOME/buster-fast-bench/4961-erff-claude
C=/var/lib/buster-9700x/corpora/preprocessor-391e729af658; M=$C/libc/musl
FL="-w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 -I$M/arch/x86_64 -I$M/arch/generic -I$C/musl-generated/obj/src/internal -I$M/src/include -I$M/src/internal -I$C/musl-generated/obj/include -I$M/include"
rm -rf "$out"; mkdir -p "$out/single" "$out/given" "$out/rev" "$out/shuf"
(cd "$out/single" && for f in $(cat "$W/musl.files"); do "$cc" -c $FL "$f" || echo "single failed $f"; done)
for o in given rev shuf; do
  lst="$W/musl.files"; [ $o = rev ] && lst="$W/musl.rev"; [ $o = shuf ] && lst="$W/musl.shuf"
  (cd "$out/$o" && "$cc" -c $FL $(cat "$lst") || echo "batch $o failed")
  n=0; d=""
  for f in $(cat "$W/musl.files"); do b=$(basename "$f" .c).o; if ! cmp -s "$out/single/$b" "$out/$o/$b"; then n=$((n+1)); d="$d $(basename "$f")"; fi; done
  echo "musl $o: $n of $(wc -l < "$W/musl.files") differ from alone:$d"
done
