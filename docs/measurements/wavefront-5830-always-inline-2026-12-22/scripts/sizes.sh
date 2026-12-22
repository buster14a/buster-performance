S=/tmp/claude-0/s/634105549498/scratchpad; cd $S/wf-inputs/raddebugger/build; Q=$S/wf-inputs/corpus/sqlite; M=$S/wf-inputs/corpus
RD=(-c -w -mcx16 -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 '-DBUILD_GIT_HASH="5b0d5f6"' -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103 -nostdinc -I../src -I../local $(pkg-config --cflags freetype2) -isystem $(clang -print-resource-dir)/include -isystem /usr/include/x86_64-linux-gnu -isystem /usr/include)
a=$1; D=$S/z/$a-p0; O=$S/sz-$a; rm -rf $O; mkdir -p $O/lua $O/musl
for u in radbin/radbin_main linker/lnk raddbg/raddbg_main metagen/metagen_main raddbg_server/raddbg_server_main; do $D "${RD[@]}" ../src/$u.c -o $O/$(basename $u).o || echo fail $u; done
for u in sqlite3 shell; do $D -c -w -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_RTREE -I$Q $Q/$u.c -o $O/$u.o; done; $D -c -w -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_RTREE -I$Q $S/speedtest1.c -o $O/speedtest1.o
(cd $O/lua; $D -c -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX $(ls $S/wf-inputs/lua/src/*.c | grep -v /luac))
#clang -no-pie $O/sqlite3.o $O/speedtest1.o -o $O/speedtest1 -lm -ldl; clang -no-pie $O/lua/*.o -o $O/luabin -lm -ldl
