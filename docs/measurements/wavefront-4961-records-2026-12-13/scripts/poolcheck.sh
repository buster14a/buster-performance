#!/usr/bin/env bash
# usage: poolcheck.sh TREE OUTDIR  -- (under the lock) the preamble pool's check, record bytes and in-process timing on
# the fixtures (check.sh), syn_headers_200 and musl, with TREE's buster-wf
set -uo pipefail
t="$1"; out="$2"; mkdir -p "$out"
D=$HOME/buster-fast-bench/4961-records-claude
bin=$D/bin/$t
SY=$HOME/buster-fast-bench/wf-vs-tape-agy/synth/syn_headers_200
C=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
M=$C/libc/musl
MF="-w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 -I$M/arch/x86_64 -I$M/arch/generic -I$C/musl-generated/obj/src/internal -I$M/src/include -I$M/src/internal -I$C/musl-generated/obj/include -I$M/include"
if [ -f "$D/$t/tests/wavefront/preamble/check.sh" ]; then
  taskset -c 2 sh "$D/$t/tests/wavefront/preamble/check.sh" "$bin/buster-wf" "$bin/buster-wf-cc" > "$out/fixtures.txt" 2>&1; echo "fixtures exit=$?" >> "$out/fixtures.txt"
fi
cd "$SY"
taskset -c 2 "$bin/buster-wf" --bench-restore 20000 --reps 31 -I"$SY/inc" -- $(ls "$SY"/*.c) > "$out/syn.txt" 2>&1; echo "syn exit=$?" >> "$out/syn.txt"
cd "$M"
taskset -c 2 "$bin/buster-wf" --bench-restore 2000 --reps 5 $MF -- $(cat "$D/musl.files") > "$out/musl.txt" 2>&1; echo "musl exit=$?" >> "$out/musl.txt"
