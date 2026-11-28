#!/bin/bash
# $1: the harness; $2: musl, lua or tiny; $3: the object's name.
export FEATURES=/home/david/buster-fast-bench/3703-claude-front/features.txt
if [ "$2" = musl ]; then
  options=(-D_XOPEN_SOURCE=700 -I/var/lib/buster-9700x/corpora/preprocessor-391e729af658/libc/musl/arch/x86_64 -I/var/lib/buster-9700x/corpora/preprocessor-391e729af658/libc/musl/arch/generic -I/var/lib/buster-9700x/corpora/preprocessor-391e729af658/musl-generated/obj/src/internal -I/var/lib/buster-9700x/corpora/preprocessor-391e729af658/libc/musl/src/include -I/var/lib/buster-9700x/corpora/preprocessor-391e729af658/libc/musl/src/internal -I/var/lib/buster-9700x/corpora/preprocessor-391e729af658/musl-generated/obj/include -I/var/lib/buster-9700x/corpora/preprocessor-391e729af658/libc/musl/include)
elif [ "$2" = lua ]; then
  options=(-DLUA_COMPAT_5_3 -DLUA_USE_LINUX -I/home/david/buster-fast-bench/3703-claude-front/lua/src -isystem /var/lib/buster-9700x/corpora/preprocessor-391e729af658/headers/usr/lib/clang/23/include -isystem /var/lib/buster-9700x/corpora/preprocessor-391e729af658/headers/usr/local/include -isystem /var/lib/buster-9700x/corpora/preprocessor-391e729af658/headers/usr/include)
else
  options=()
fi
if [ "$2" = tiny ]; then
  for i in $(seq 1 1000); do
    "$1" --predefines /var/lib/buster-9700x/corpora/preprocessor-391e729af658/provenance/gnu17-pinned-predefines.txt /home/david/buster-fast-bench/3703-claude-front/results/f12-tiny.c -o "$3" > /dev/null 2>&1
  done
else
  while read -r unit; do
    "$1" --predefines /var/lib/buster-9700x/corpora/preprocessor-391e729af658/provenance/gnu17-pinned-predefines.txt "${options[@]}" "$unit" -o "$3" > /dev/null 2>&1
  done < "/home/david/buster-fast-bench/3703-claude-front/results/f12-small-$2.list"
fi
rm -f "$3"
