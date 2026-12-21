#!/bin/bash
set -euo pipefail
ROOT="$HOME/buster-fast-bench/5746-opencode-deepseek-max"
C=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
pad="$1"; input="$2"; reps="$3"; out="$4"; raw="$5"
mkdir -p /dev/shm/5746-bench/sqlite /dev/shm/5746-bench/shell /dev/shm/5746-bench/musl
case "$input" in
 sqlite3) cwd=/dev/shm/5746-bench/sqlite; bytes=9507037; base_args=(-w -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION "-I$C/sqlite" "$C/sqlite/sqlite3.c" -o a.o);;
 shell) cwd=/dev/shm/5746-bench/shell; bytes=0; base_args=(-w -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION "-I$C/sqlite" "$C/sqlite/shell.c" -o a.o);;
 musl) cwd=/dev/shm/5746-bench/musl; bytes=0; mapfile -t mf < "$ROOT/musl.list"; base_args=(-w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 "-I$C/libc/musl/arch/x86_64" "-I$C/libc/musl/arch/generic" "-I$C/musl-generated/obj/src/internal" "-I$C/libc/musl/src/include" "-I$C/libc/musl/src/internal" "-I$C/musl-generated/obj/include" "-I$C/libc/musl/include" -c "${mf[@]}");;
esac
cmd=("$ROOT/bin/wf_bench" --cpu 2 --reps "$reps" --repeat 2 --sibling-max 2 --bytes "$bytes" -C "$cwd" --raw "$raw" --pair --)
labels=(base ipra head)
for i in 0 1 2; do
  [ "$i" -gt 0 ] && cmd+=(:::)
  if [ "$input" = musl ]; then
    cmd+=("${labels[$i]}" "$ROOT/nat3/${labels[$i]}-p$pad" "${base_args[@]}")
  else
    args=("${base_args[@]}")
    args[-1]="$([ $i -eq 0 ] && echo a || ([ $i -eq 1 ] && echo b || echo c)).o"
    cmd+=("${labels[$i]}" "$ROOT/nat3/${labels[$i]}-p$pad" "${args[@]}")
  fi
done
"${cmd[@]}" > "$out" 2>&1
