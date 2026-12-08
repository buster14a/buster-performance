#!/bin/bash
# cmp.sh NAME COMPILER: real links by COMPILER into rf/cmp/NAME: hello, the sqlite3 shell and Lua, each as a dynamic
# PIE, a static executable, a static PIE and (sqlite3.c, Lua's library units) a shared library; then their SHA-256.
S=/tmp/claude-0/s/088835983725/scratchpad
name=$1; C=$2
out=$S/rf/cmp/$name; rm -rf "$out"; mkdir -p "$out"
export XDG_CACHE_HOME=$out/cache
cd $S/dl || exit 1
printf '#include <stdio.h>\nint main(void)\n{\n    printf("hello\\n");\n    return 0;\n}\n' > hello.c
for mode in dynamic static static-pie; do
    flag=; [ $mode = static ] && flag=-static; [ $mode = static-pie ] && flag=-static-pie
    $C $flag -o $out/hello-$mode hello.c > $out/hello-$mode.log 2>&1; echo "hello $mode $?" >> $out/status
    (cd sqlite/sqlite-amalgamation-3500400 && $C $flag -o $out/sqlite-$mode shell.c sqlite3.c -lm > $out/sqlite-$mode.log 2>&1; echo "sqlite $mode $?" >> $out/status)
    (cd lua/lua-5.4.8/src && $C $flag -DLUA_USE_POSIX -o $out/lua-$mode $(ls *.c | grep -v '^luac.c$') -lm > $out/lua-$mode.log 2>&1; echo "lua $mode $?" >> $out/status)
done
(cd sqlite/sqlite-amalgamation-3500400 && $C -shared -fPIC -o $out/libsqlite3.so sqlite3.c > $out/sqlite-shared.log 2>&1; echo "sqlite shared $?" >> $out/status)
(cd lua/lua-5.4.8/src && $C -shared -fPIC -DLUA_USE_POSIX -o $out/liblua.so $(ls *.c | grep -v '^luac\?.c$') > $out/lua-shared.log 2>&1; echo "lua shared $?" >> $out/status)
(cd $out && sha256sum hello-* sqlite-dynamic sqlite-static sqlite-static-pie lua-dynamic lua-static lua-static-pie lib*.so 2>/dev/null | grep -v '\.log' > $out/sums.txt)
echo done >> $out/status
