#!/bin/bash
# luaport.sh NAME LUA: Lua 5.4.8's test suite in its portable mode (`-e "_U=true"`: for an interpreter built as
# released, without the suite's internal library and C libraries) run by the interpreter LUA in a copy of the suite
# (OUT/NAME). Standard input is a pipe, as luafull.sh's.
name=$1; lua=$(readlink -f "$2")
T=/home/user/work/lua-tests/suite/lua-5.4.8-tests; OUT=/home/user/work/lua-tests/port
D=$OUT/$name; [ -e "$D" ] && { echo "$D exists"; exit 1; }; mkdir -p "$D" && cp -r "$T" "$D/" || exit 1
cd "$D/lua-5.4.8-tests" || exit 1
: | timeout 3000 "$lua" -e "_U=true" all.lua > "$D/all.out" 2>&1; rc=${PIPESTATUS[1]}
echo "all.lua, portable mode: exit $rc"
tail -4 "$D/all.out" | cut -c1-160
