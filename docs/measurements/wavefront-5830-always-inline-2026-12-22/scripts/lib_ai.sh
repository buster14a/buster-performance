#!/bin/bash
# lib_ai.sh DRV: Lua and SQLite with every static function always_inline, built by DRV; run scripts, compare with clang's output
S=/tmp/claude-0/s/634105549498/scratchpad; D=$1; O=$S/lib-$D; mkdir -p $O $S/libsrc
if [ ! -f $S/libsrc/done ]; then cp $S/wf-inputs/lua/src/*.[ch] $S/libsrc/; for f in $S/wf-inputs/lua/src/*.c; do python3 $S/ai_ify.py $f $S/libsrc/$(basename $f) 2>>$S/libsrc/n; done; cp $S/wf-inputs/corpus/sqlite/sqlite3.h $S/libsrc/; python3 $S/ai_ify.py $S/wf-inputs/corpus/sqlite/sqlite3.c $S/libsrc/sqlite3.c 2>>$S/libsrc/n;  python3 $S/ai_ify.py $S/wf-inputs/corpus/sqlite/shell.c $S/libsrc/shell.c 2>>$S/libsrc/n; touch $S/libsrc/done; fi
L=; for f in $S/libsrc/l*.c; do b=$(basename $f .c); [ $b = luac ] && continue; $S/bin/$D -c -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX $f -o $O/$b.o || echo "FAIL $b"; L="$L $O/$b.o"; done
clang -no-pie $L -o $O/lua -lm -ldl || echo linkfail
$S/bin/$D -c -w $S/libsrc/sqlite3.c -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_RTREE -DSQLITE_ENABLE_FTS5 -I$S/libsrc -o $O/sqlite3.o || echo FAIL sqlite3
$S/bin/$D -c -w $S/libsrc/shell.c -I$S/libsrc -DSQLITE_THREADSAFE=0 -o $O/shell.o || echo FAIL shell
clang -no-pie $O/sqlite3.o $O/shell.o -o $O/sql -lm -ldl || echo linkfail
size $O/lua $O/sql | awk 'NR>1{print $1,$6}'; objdump -d $O/lua $O/sql | grep -c "call "
