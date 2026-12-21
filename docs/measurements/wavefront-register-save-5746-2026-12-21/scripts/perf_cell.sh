#!/bin/bash
set -euo pipefail
ROOT="$HOME/buster-fast-bench/5746-opencode-deepseek-max"
C=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
bin="$1"; input="$2"; reps="$3"; tag="$4"; idx="$5"
mkdir -p "$ROOT/results2" /dev/shm/5746-bench/sqlite /dev/shm/5746-bench/shell /dev/shm/5746-bench/musl
case "$input" in
  sqlite3)
    cd /dev/shm/5746-bench/sqlite
    args=(-w -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION "-I$C/sqlite" "$C/sqlite/sqlite3.c" -o "q${idx}.o")
    ;;
  shell)
    cd /dev/shm/5746-bench/shell
    args=(-w -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION "-I$C/sqlite" "$C/sqlite/shell.c" -o "h${idx}.o")
    ;;
  musl)
    cd /dev/shm/5746-bench/musl
    mapfile -t mf < "$ROOT/musl.list"
    args=(-w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 "-I$C/libc/musl/arch/x86_64" "-I$C/libc/musl/arch/generic" "-I$C/musl-generated/obj/src/internal" "-I$C/libc/musl/src/include" "-I$C/libc/musl/src/internal" "-I$C/musl-generated/obj/include" "-I$C/libc/musl/include" -c "${mf[@]}")
    ;;
  *) echo "bad input"; exit 2;;
esac
perf stat -j -r "$reps" -e cycles:u,instructions:u,branch-misses:u,ic_tag_hit_miss.instruction_cache_miss:u,op_cache_hit_miss.op_cache_miss:u -- "$bin" "${args[@]}" > "$ROOT/results2/$tag.json" 2>&1
