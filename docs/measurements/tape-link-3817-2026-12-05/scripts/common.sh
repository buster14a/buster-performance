# Shared settings of #3817 step 2's link measurement (2026-12-05): today's link of the full pipeline's units against
# tape's objects through the foreign-object path, in one binary (buster main at COMMIT).
# W keeps the tree, scripts, lists and results; T, on tmpfs, the timed runs' outputs.
# O is compiler-comparison-2026-11-30's harness, whose inputs (Lua, speedtest1) and runner are read from it.
W=$HOME/buster-fast-bench/3817-claude-link
T=/tmp/3817-claude-link
B=$W/tree/build/compiler
O=$HOME/buster-fast-bench/compare-claude-hlhm2c
CORPUS=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
SQLITE=$CORPUS/sqlite
LUA=$O/inputs/lua-5.4.8/src
COMMIT=fe606dc70c9dcefaac26b3fd87522a5acd6368c0
export EXCLUSIVE_OWNER=3817-claude-link
export EXCLUSIVE_TITLE="buster#3817 step 2: executables and several files by the tape path"
export EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3817
LOCK=$HOME/buster-fast-bench/exclusive.sh
SQLITE_FLAGS="-DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I$SQLITE -I$O/inputs"
LUA_FLAGS="-std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX"
LUA_UNITS="lapi lcode lctype ldebug ldo ldump lfunc lgc llex lmem lobject lopcodes lparser lstate lstring ltable ltm lundump lvm lzio lauxlib lbaselib lcorolib ldblib liolib lmathlib loadlib loslib lstrlib ltablib lutf8lib linit lua"
snapshot() { echo "== $1 $(date -Is) loadavg $(cat /proc/loadavg)"; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -8; }
