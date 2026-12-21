#!/bin/bash
set -euo pipefail
ROOT="$HOME/buster-fast-bench/5746-opencode-deepseek-max"
C=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
pad="$1"; input="$2"; reps="$3"; out="$4"
mkdir -p /dev/shm/5746-bench/sqlite /dev/shm/5746-bench/shell /dev/shm/5746-bench/musl
case "$input" in
  sqlite3)
    cwd=/dev/shm/5746-bench/sqlite; bytes=9507037
    args=(-w -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION "-I$C/sqlite" "$C/sqlite/sqlite3.c")
    ;;
  shell)
    cwd=/dev/shm/5746-bench/shell; bytes=0
    args=(-w -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION "-I$C/sqlite" "$C/sqlite/shell.c")
    ;;
  musl)
    cwd=/dev/shm/5746-bench/musl; bytes=0
    mapfile -t mf < "$ROOT/musl.list"
    args=(-w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 "-I$C/libc/musl/arch/x86_64" "-I$C/libc/musl/arch/generic" "-I$C/musl-generated/obj/src/internal" "-I$C/libc/musl/src/include" "-I$C/libc/musl/src/internal" "-I$C/musl-generated/obj/include" "-I$C/libc/musl/include" -c "${mf[@]}")
    ;;
  *) echo bad; exit 2;;
esac
arms=(today ipra none cut most)
cmd=(
  "$ROOT/bin/wf_bench" --cpu 2 --reps "$reps" --repeat 2 --sibling-max 2 --bytes "$bytes" -C "$cwd" --raw "$ROOT/pair-$input-p$pad.raw" --pair --
)
for i in 0 1 2 3 4; do
  [ "$i" -gt 0 ] && cmd+=(:::)
  if [ "$input" = musl ]; then
    cmd+=("${arms[$i]}" "$ROOT/bin2/buster-wf-cc-${arms[$i]}-p$pad" "${args[@]}")
  else
    cmd+=("${arms[$i]}" "$ROOT/bin2/buster-wf-cc-${arms[$i]}-p$pad" "${args[@]}" -o "o$i.o")
  fi
done
"${cmd[@]}" > "$out" 2>&1
