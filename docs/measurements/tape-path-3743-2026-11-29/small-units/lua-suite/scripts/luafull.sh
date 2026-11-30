#!/bin/bash
# luafull.sh NAME COMPILER...: Lua 5.4.8 built with its test suite's internal library (ltests.c and LUA_USER_H
# "ltests.h": every assertion of the interpreter on, no jump table in the VM) and readline, as its makefile's
# linux-readline target (main.lua's tests of the prompt expect readline's echo), each unit compiled by COMPILER... -c
# and linked by clang; the suite's five C libraries compiled the same way; then all.lua run in the complete mode in
# a copy of the suite (OUT/NAME). A line for the build (which path wrote each object) and the suite's last lines.
name=$1; shift
S=/home/user/work/small/inputs/lua-5.4.8/src; T=/home/user/work/lua-tests/suite/lua-5.4.8-tests; OUT=/home/user/work/lua-tests/full
D=$OUT/$name; [ -e "$D" ] && { echo "$D exists"; exit 1; }; mkdir -p "$D/obj" && cp -r "$T" "$D/" || exit 1
F=(-std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -DLUA_USE_READLINE '-DLUA_USER_H="ltests.h"' -I"$T/ltests" -I"$S")
cd "$D/obj" || exit 1
for f in "$S"/*.c "$T/ltests/ltests.c"; do
  b=$(basename "$f" .c); [ "$b" = luac ] && continue
  "$@" "${F[@]}" -c "$f" -o "$b.o" 2> "$b.err" || { echo "FAILED to compile $b: $(head -2 "$b.err")"; exit 1; }
done
echo "objects: $(ls *.o | wc -l), written by: $(for o in *.o; do readelf -p .comment "$o" 2>/dev/null | grep -o 'buster[a-z ]*\|clang version [0-9.]*' | head -1; done | sort | uniq -c | tr '\n' ' ')"
clang -o "$D/lua" *.o -lm -ldl -lreadline -Wl,-E 2> link.err || { echo "link FAILED: $(head -3 link.err)"; exit 1; }
cd "$D/lua-5.4.8-tests/libs" || exit 1
for pair in lib1:lib1 lib11:lib11 lib2:lib2 lib21:lib21 lib22:lib2-v2; do
  src=${pair%%:*}; so=${pair##*:}
  "$@" -std=gnu99 -fPIC -I"$S" -c "$src.c" -o "$src.o" 2> "$src.err" && clang -shared -o "$so.so" "$src.o" || { echo "library $src FAILED: $(head -2 "$src.err")"; exit 1; }
done
touch all
echo "libraries: $(ls *.so | tr '\n' ' '), written by: $(for o in *.o; do readelf -p .comment "$o" 2>/dev/null | grep -o 'buster[a-z ]*\|clang version [0-9.]*' | head -1; done | sort | uniq -c | tr '\n' ' ')"
cd "$D/lua-5.4.8-tests" || exit 1
s=$(date +%s)
# (Standard input is a pipe: files.lua expects a seek on it to fail, as on a terminal, and /dev/null takes one.)
: | timeout 3000 "$D/lua" all.lua > "$D/all.out" 2>&1; rc=${PIPESTATUS[1]}
echo "all.lua, complete mode: exit $rc in $(( $(date +%s) - s )) s"
tail -6 "$D/all.out" | cut -c1-160
