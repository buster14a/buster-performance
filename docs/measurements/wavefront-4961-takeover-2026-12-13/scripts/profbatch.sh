#!/usr/bin/env bash
# usage: profbatch.sh BIN OUTPREFIX : cycles:u by symbol over 20 runs of the headers_200 batch and 5 of the musl batch
set -uo pipefail
C=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
SY=$HOME/buster-fast-bench/wf-vs-tape-agy/synth
M=$C/libc/musl
MF="-w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 -I$M/arch/x86_64 -I$M/arch/generic -I$C/musl-generated/obj/src/internal -I$M/src/include -I$M/src/internal -I$C/musl-generated/obj/include -I$M/include"
S=$(mktemp -d /dev/shm/wfpb.XXXXXX)
trap 'rm -rf "$S"' EXIT
cp "$1" "$S/cc"
export LC_ALL=C
{ for d in $(ls -d "$M"/src/*/ | sort); do ls "${d}"x86_64/*.c 2>/dev/null | sort; done; for d in $(ls -d "$M"/src/*/ | sort); do ls "${d}"*.c 2>/dev/null | sort; done; } | awk -F/ '!seen[$NF]++' > "$S/musl.files"
mkdir -p "$S/b"
cd "$S/b" || exit 1
H=$(ls "$SY"/syn_headers_200/*.c | tr '\n' ' ')
taskset -c 2 perf record -q -e cycles:u -c 10000 -o "$S/h.data" -- bash -c "for i in \$(seq 20); do $S/cc -c -w -I$SY/syn_headers_200/inc $H; done" > /dev/null 2>&1
perf report -q -i "$S/h.data" --sort symbol --stdio 2>/dev/null | head -40 > "$2-headers.txt"
MU=$(cat "$S/musl.files" | tr '\n' ' ')
taskset -c 2 perf record -q -e cycles:u -c 10000 -o "$S/m.data" -- bash -c "for i in \$(seq 5); do $S/cc -c $MF $MU; done" > /dev/null 2>&1
perf report -q -i "$S/m.data" --sort symbol --stdio 2>/dev/null | head -60 > "$2-musl.txt"
