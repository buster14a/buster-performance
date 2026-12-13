#!/usr/bin/env bash
# usage: orders.sh CC OUT [extra flags]  -- musl batches in given and reverse order, and the three units alone
set -uo pipefail
cc="$1"; out="$2"; shift 2; W=$HOME/buster-fast-bench/4961-erff-claude
C=/var/lib/buster-9700x/corpora/preprocessor-391e729af658; M=$C/libc/musl
MF="-w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 -I$M/arch/x86_64 -I$M/arch/generic -I$C/musl-generated/obj/src/internal -I$M/src/include -I$M/src/internal -I$C/musl-generated/obj/include -I$M/include"
rm -rf "$out"; mkdir -p "$out/given" "$out/rev" "$out/alone"
(cd "$out/given" && "$cc" -c $MF "$@" $(cat "$W/musl.files") 2> err.txt)
(cd "$out/rev" && "$cc" -c $MF "$@" $(cat "$W/musl.rev") 2> err.txt)
for u in src/math/erff.c src/math/sinl.c src/math/tanl.c; do (cd "$out/alone" && "$cc" -c $MF "$@" "$M/$u" 2>> err.txt); b=$(basename $u .c).o
  printf '%s alone==given:%s alone==rev:%s\n' "$u" "$(cmp -s "$out/alone/$b" "$out/given/$b" && echo yes || echo no)" "$(cmp -s "$out/alone/$b" "$out/rev/$b" && echo yes || echo no)"; done
