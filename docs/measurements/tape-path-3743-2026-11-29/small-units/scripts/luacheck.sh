#!/bin/bash
# luacheck.sh [OBJECTS]: Lua linked from a directory of the units' objects (default: the census's) against a clang -O1
# build of the same sources: the comparison's five scripts' output must be the same. A line a check.
W=/home/user/work/small; S=$W/inputs/lua-5.4.8/src; O=${1:-/tmp/claude-0/small-lua}; R=/tmp/claude-0/lua-ref
if [ ! -x $R/lua ]; then
  mkdir -p $R && (cd $R && for f in $S/*.c; do clang -O1 -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c $f -o $(basename $f .c).o; done && clang -o lua $(ls *.o | grep -v '^luac.o$') -lm -ldl) || { echo "reference build failed"; exit 1; }
fi
clang -o $O/lua $(ls $O/*.o | grep -v '/luac.o$') -lm -ldl 2> $O/link.err || { echo "link FAILED: $(head -3 $O/link.err)"; exit 1; }
echo "written by: $(for f in $O/*.o; do readelf -p .comment $f 2>/dev/null | grep -o 'buster[a-z ]*' | head -1; done | sort | uniq -c | tr '\n' ' ')"
for s in arithmetic calls closures strings tables; do
  a=$(timeout 300 $R/lua $W/inputs/scripts/lua/$s.lua 2>&1 | sha256sum | cut -c1-16); b=$(timeout 300 $O/lua $W/inputs/scripts/lua/$s.lua 2>&1 | sha256sum | cut -c1-16)
  echo "script $s: $([ "$a" = "$b" ] && echo same || echo DIFFERENT) ($b)"
done
