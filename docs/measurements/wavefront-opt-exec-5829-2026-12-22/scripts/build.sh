#!/bin/bash
# build.sh OUT OPT WFCC : the arms o0 (buster-wf-cc), opt (buster-wf-opt -O2 --opt-strict), cl0 and cl2 (clang -O0/-O2), each of speedtest1 and
# Lua in three link orders, static
S=/tmp/claude-0/s/463728101150/scratchpad; O=$1; OPT=$2; CC=$3; mkdir -p $O; cd $O; set -e
I=$S/inputs/corpus/sqlite; L=$S/inputs/lua/src; SF="-DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION -I$I"
printf '__asm__(".text\\n.globl rt_pad\\nrt_pad:\\n.fill 1040,1,0xcc\\n");\n' > pad.c; clang -c pad.c -o pad.o
for a in ${ARMS}; do
  case $a in fold) c="$FOLD -w -O2 --opt-strict";; o0) c="$CC -w";; opt) c="$OPT -w -O2 --opt-strict";; cl0) c="clang -w -O0";; cl2) c="clang -w -O2";; esac
  mkdir -p $a; $c $SF -c $I/sqlite3.c -o $a/sqlite3.o & $c $SF -c $S/s3/sq/speedtest1.c -o $a/speedtest1.o & wait
  for f in $(cd $L; ls *.c | grep -v '^luac\.c$'); do $c -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_POSIX -c $L/$f -o $a/lua_${f%.c}.o; done
  clang -static -o $a.st.0 $a/sqlite3.o $a/speedtest1.o -lm; clang -static -o $a.st.1 $a/speedtest1.o $a/sqlite3.o -lm; clang -static -o $a.st.2 pad.o $a/sqlite3.o $a/speedtest1.o -lm
  l=$(ls $a/lua_*.o); clang -static -o $a.lua.0 $l -lm 2>/dev/null; clang -static -o $a.lua.1 $(echo $l | tr ' ' '\n' | tac) -lm 2>/dev/null; clang -static -o $a.lua.2 $(echo $l | tr ' ' '\n' | shuf --random-source=<(yes 7)) -lm 2>/dev/null
done
ls -la *.st.? *.lua.? | awk '{print $5,$9}'
