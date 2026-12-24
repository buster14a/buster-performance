#!/bin/bash
# pp.sh W: each unit preprocessed by clang, and rewritten
W=$1; I=$W/inputs; R=$W/rt; cd $R
rad=(-w -mcx16 -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 '-DBUILD_GIT_HASH="5b0d5f6"' -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103 -U__TIME__ '-D__TIME__="00:00:00"' -U__DATE__ '-D__DATE__="Dec 24 2026"' -nostdinc -I../src -I../local $(pkg-config --cflags freetype2) -isystem $W/clanginc -isystem /usr/include/x86_64-linux-gnu -isystem /usr/include)
(cd $I/raddebugger/build; clang -O2 -E -P "${rad[@]}" ../src/linker/lnk.c -o $R/lnk.i & clang -O2 -E -P "${rad[@]}" ../src/radbin/radbin_main.c -o $R/radbin.i & clang -O2 -E -P -w -I$I/corpus/sqlite -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION $I/corpus/sqlite/sqlite3.c -o $R/sqlite3.i; wait)
sed -i 's/\b__alignof\b/__alignof__/g; 1i #include "empty1.c"\n#include "empty2.c"\n#include "empty3.c"' lnk.i radbin.i
for u in lnk radbin sqlite3; do /usr/bin/python3.12 $R/rewrite.py $u.i $W/out/$u.pre.tsv $W/out/$u.post.tsv $u.subst.i $u.check.i & done; wait
ls -la *.i | awk '{print $5,$9}'
