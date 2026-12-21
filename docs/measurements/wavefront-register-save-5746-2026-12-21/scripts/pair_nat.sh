#!/bin/bash
set -euo pipefail
ROOT="$HOME/buster-fast-bench/5746-opencode-deepseek-max"
C=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
pad="$1"; input="$2"; out="$3"
mkdir -p /dev/shm/5746-bench/sqlite /dev/shm/5746-bench/shell /dev/shm/5746-bench/musl
case "$input" in
 sqlite3) cwd=/dev/shm/5746-bench/sqlite; bytes=9507037; args=(-w -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION "-I$C/sqlite" "$C/sqlite/sqlite3.c" -o a.o);;
 shell) cwd=/dev/shm/5746-bench/shell; bytes=0; args=(-w -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION "-I$C/sqlite" "$C/sqlite/shell.c" -o a.o);;
 musl) cwd=/dev/shm/5746-bench/musl; bytes=0; mapfile -t mf < "$ROOT/musl.list"; args=(-w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 "-I$C/libc/musl/arch/x86_64" "-I$C/libc/musl/arch/generic" "-I$C/musl-generated/obj/src/internal" "-I$C/libc/musl/src/include" "-I$C/libc/musl/src/internal" "-I$C/musl-generated/obj/include" "-I$C/libc/musl/include" -c "${mf[@]}");;
esac
"$ROOT/bin/wf_bench" --cpu 2 --reps 21 --repeat 2 --sibling-max 2 --bytes "$bytes" -C "$cwd" --pair -- today "$ROOT/bin2/buster-wf-cc-today-p$pad" "${args[@]}" ::: natcut "$ROOT/nat/cut-p$pad" "${args[@]}" > "$out" 2>&1
