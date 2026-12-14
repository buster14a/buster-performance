#!/bin/bash
# The G1 lists (abrun's: a directory, then the compiler's arguments, tab-separated): A the default -Wall -c (the -Wall
# variant), B --no-tape -Wall -c (the full pipeline), for the empty unit, sqlite3.c, Lua's 33 units and musl's 1,355.
set -u
D=$HOME/buster-fast-bench/4250-claude
CORPUS=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
LUA=$HOME/buster-fast-bench/2042-claude/inputs/lua-5.4.8/src
MUSL=$CORPUS/libc/musl
MUSLGEN=$CORPUS/musl-generated
W=$D/work
mkdir -p $W $D/lists
: > $W/empty.c
cp ~/buster-fast-bench/3817-S-claude-wvj0l3/abrun.c $D/abrun.c && cc -O2 -o $D/abrun $D/abrun.c
t=$'\t'
sq="-DSQLITE_OMIT_LOAD_EXTENSION${t}-DSQLITE_THREADSAFE=0${t}-DSQLITE_ENABLE_MEMSYS5${t}-DSQLITE_ENABLE_RTREE${t}-I$CORPUS/sqlite"
lua="-std=gnu99${t}-DLUA_COMPAT_5_3${t}-DLUA_USE_LINUX"
musl="-std=c99${t}-nostdinc${t}-ffreestanding${t}-D_XOPEN_SOURCE=700${t}-I$MUSL/arch/x86_64${t}-I$MUSL/arch/generic${t}-I$MUSLGEN/obj/src/internal${t}-I$MUSL/src/include${t}-I$MUSL/src/internal${t}-I$MUSLGEN/obj/include${t}-I$MUSL/include"
for side in A B; do
  extra=$([ $side = B ] && echo "--no-tape${t}" || echo "")
  printf '%s\t%s-Wall\t-c\t%s\t-o\t%s\n' "$W" "$extra" "$W/empty.c" "$W/empty-$side.o" > $D/lists/empty.$side
  printf '%s\t%s-Wall\t%s\t-c\t%s\t-o\t%s\n' "$W" "$extra" "$sq" "$CORPUS/sqlite/sqlite3.c" "$W/sqlite-$side.o" > $D/lists/sqlite.$side
  : > $D/lists/lua.$side
  for f in $(sed 's|.*/||' ~/buster-fast-bench/3817-step2-claude/lists/lua); do
    printf '%s\t%s-Wall\t%s\t-c\t%s\t-o\t%s\n' "$W" "$extra" "$lua" "$LUA/$f" "$W/lua-$side-${f%.c}.o" >> $D/lists/lua.$side
  done
  : > $D/lists/musl.$side
  i=0
  while read -r f; do
    i=$((i+1))
    printf '%s\t%s-Wall\t%s\t-c\t%s\t-o\t%s\n' "$W" "$extra" "$musl" "$f" "$W/musl-$side-$i.o" >> $D/lists/musl.$side
  done < ~/buster-fast-bench/3817-step2-claude/lists/musl
done
wc -l $D/lists/*
