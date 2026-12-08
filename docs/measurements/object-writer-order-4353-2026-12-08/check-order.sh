#!/bin/sh
S=/tmp/claude-1000/s/014072117915/scratchpad
W=/home/david/dev/ai/chatgpt/buster/.claude/worktrees/object-writer-rela-order-4353-f98a26
LUA=/home/david/buster-lab/inputs/lua-5.4.8/src
export CORES_TITLE="#4353 object-writer order check"
export CORES_LINK="https://github.com/buster14a/buster/issues/4353"
cd "$S/census" || exit 1
cores -n 1 -- "$S/base/build/compiler" -c -g -I"$LUA" -o lapi-base.o "$LUA/lapi.c" > "$S/results/lapi-base.log" 2>&1
echo "base compile exit $?"
cores -n 1 -- "$W/build/compiler" -c -g -I"$LUA" -o lapi-after.o "$LUA/lapi.c" > "$S/results/lapi-after.log" 2>&1
echo "after compile exit $?"
readelf -rW lapi-base.o > lapi-base.readelf 2>&1
readelf -rW lapi-after.o > lapi-after.readelf 2>&1
python3 -I "$S/check-order.py" lapi-base.readelf lapi-after.readelf | tee "$S/results/lapi-order.txt"
