#!/usr/bin/env bash
# usage: profmusl.sh BIN OUTPREFIX : musl's 1,336-unit batch in one process: perf stat (5 runs), then cycles:u and
#   cycles:k by symbol over 5 runs each; full reports are written, then cut
set -uo pipefail
C=/var/lib/buster-9700x/corpora/preprocessor-391e729af658; M=$C/libc/musl
W=$HOME/buster-fast-bench/wf-4961-claude
MF="-w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 -I$M/arch/x86_64 -I$M/arch/generic -I$C/musl-generated/obj/src/internal -I$M/src/include -I$M/src/internal -I$C/musl-generated/obj/include -I$M/include"
S=$(mktemp -d /dev/shm/wfpm.XXXXXX)
trap 'rm -rf "$S"' EXIT
cp --reflink=never "$1" "$S/cc"; sync
MU=$(cat "$W/musl.files" | tr '\n' ' ')
mkdir -p "$S/b"; cd "$S/b" || exit 1
taskset -c 2 perf stat -r 5 -e task-clock,page-faults,cycles:u,cycles:k,instructions:u,instructions:k -- $S/cc -c $MF $MU > /dev/null 2> "$2-stat.txt"
taskset -c 2 perf record -q -e cycles:u -c 20000 -o "$S/u.data" -- bash -c "for i in \$(seq 5); do $S/cc -c $MF $MU; done" > /dev/null 2>&1
perf report -q -i "$S/u.data" --comm cc --sort symbol --stdio > "$S/u.txt" 2>/dev/null
head -80 "$S/u.txt" > "$2-user.txt"
taskset -c 2 perf record -q -e cycles:k -c 20000 -o "$S/k.data" -- bash -c "for i in \$(seq 5); do $S/cc -c $MF $MU; done" > /dev/null 2>&1
perf report -q -i "$S/k.data" --comm cc --sort symbol --stdio > "$S/k.txt" 2>/dev/null
head -50 "$S/k.txt" > "$2-kernel.txt"
