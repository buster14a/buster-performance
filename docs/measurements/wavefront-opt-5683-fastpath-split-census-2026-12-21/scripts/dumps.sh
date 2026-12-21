#!/usr/bin/env bash
# WFIRBIN1 dumps for part 2, with the flags of the #5692 record's 5692-dumps-main.sh (sqlite3, lvm, raddbg), plus
# Lua's other 32 units and speedtest1.c so that the dynamic profiles' functions have IR too.
# usage: dumps.sh WF_OPT_B1_TEST INPUTS OUT
set -uo pipefail
B=$1; IN=$2; OUT=$3; mkdir -p "$OUT"
SQ="$IN/wf/corpus/sqlite"; LUA="$IN/wf/lua/src"; RAD="$IN/wf/raddebugger"
SQL_FLAGS=(-w "-I$SQ" -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION)
"$B" --file "$SQ/sqlite3.c" --dump-bin "$OUT/sqlite3.wfir" "${SQL_FLAGS[@]}" > "$OUT/sqlite3.log" 2>&1; echo "sqlite3 exit $?"
ST_FLAGS=(-w "-I$SQ" -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE)
"$B" --file "$SQ/sqlite3.c" --dump-bin "$OUT/sqlite3_st.wfir" "${ST_FLAGS[@]}" > "$OUT/sqlite3_st.log" 2>&1; echo "sqlite3_st exit $?"
"$B" --file "$IN/speedtest1.c" --dump-bin "$OUT/speedtest1.wfir" "${ST_FLAGS[@]}" > "$OUT/speedtest1.log" 2>&1; echo "speedtest1 exit $?"
LUA_FLAGS=(-w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX)
for u in lapi lauxlib lbaselib lcode lcorolib lctype ldblib ldebug ldo ldump lfunc lgc linit liolib llex lmathlib lmem loadlib lobject lopcodes loslib lparser lstate lstring lstrlib ltable ltablib ltm lua lundump lutf8lib lvm lzio; do
    "$B" --file "$LUA/$u.c" --dump-bin "$OUT/lua_$u.wfir" "${LUA_FLAGS[@]}" > "$OUT/lua_$u.log" 2>&1 || echo "lua $u exit $?"
done
cp "$OUT/lua_lvm.wfir" "$OUT/lvm.wfir"
RAD_FLAGS=(--unity-lazy -w -mcx16 -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 '-DBUILD_GIT_HASH="5b0d5f6"' -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103 "-I$RAD/src" "-I$RAD/build" -I/usr/include/freetype2)
"$B" --file "$RAD/src/raddbg/raddbg_main.c" --dump-bin "$OUT/raddbg.wfir" "${RAD_FLAGS[@]}" > "$OUT/raddbg.log" 2>&1; echo "raddbg exit $?"
sha256sum "$OUT"/*.wfir
