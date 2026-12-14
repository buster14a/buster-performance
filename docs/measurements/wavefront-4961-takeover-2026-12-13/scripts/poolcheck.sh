#!/usr/bin/env bash
# usage: poolcheck.sh BIN OUTDIR  -- the preamble pool's check and timing on syn_headers_200, the fixtures and musl
set -uo pipefail
bin="$1"; out="$2"; mkdir -p "$out"
W=$HOME/buster-fast-bench/wf-4961-claude
SY=$HOME/buster-fast-bench/wf-vs-tape-agy/synth/syn_headers_200
C=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
M=$C/libc/musl
MF="-w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 -I$M/arch/x86_64 -I$M/arch/generic -I$C/musl-generated/obj/src/internal -I$M/src/include -I$M/src/internal -I$C/musl-generated/obj/include -I$M/include"
cd "$W/t-pre/tests/wavefront/preamble"
"$W/lock.sh" 'wf 4961 pool check fixtures' 120 taskset -c 2 "$bin" --bench-restore 1000 --reps 3 -Iinc -- a_1.c a_2.c a_3.c a_4.c big_1.c b_1.c b_22.c b_333.c l_1.c l_2.c l_3.c s_1.c s_2.c s_3.c t_1.c t_2.c t_3.c > "$out/fixtures.txt" 2>&1; echo "fixtures exit=$?" >> "$out/fixtures.txt"
cd "$SY"
"$W/lock.sh" 'wf 4961 pool check syn' 300 taskset -c 2 "$bin" --bench-restore 20000 --reps 31 -I"$SY/inc" -- $(ls "$SY"/*.c) > "$out/syn.txt" 2>&1; echo "syn exit=$?" >> "$out/syn.txt"
"$W/lock.sh" 'wf 4961 pool check musl' 590 taskset -c 2 "$bin" --bench-restore 2000 --reps 5 $MF -- $(cat "$W/musl.files") > "$out/musl.txt" 2>&1; echo "musl exit=$?" >> "$out/musl.txt"
