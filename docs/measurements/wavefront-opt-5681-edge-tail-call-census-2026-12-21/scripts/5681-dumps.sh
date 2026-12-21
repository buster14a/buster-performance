#!/usr/bin/env bash
# buster#5681: regenerate the B2 record's frozen WFIRBIN1 dumps with wf_opt_b1_test built from buster 61e506226c9f.
set -uo pipefail
W="$HOME/buster-fast-bench/5681-claude"
INP="$W/inputs"
CORP="/var/lib/buster-9700x/corpora/preprocessor-391e729af658"
B="$W/wf_opt_b1_test_61e5"
mkdir -p "$W/dumps"
"$B" --op-families >/dev/null 2>&1; echo "op-families exit $?"
SQL_FLAGS=(-w "-I$CORP/sqlite" -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION)
taskset -c 2 "$B" --file "$CORP/sqlite/sqlite3.c" --dump-bin "$W/dumps/sqlite3.wfir" "${SQL_FLAGS[@]}" > "$W/dumps/sqlite3.log" 2>&1; echo "sqlite3 exit $?"
LUA_FLAGS=(-w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX)
taskset -c 2 "$B" --file "$INP/lua/src/lvm.c" --dump-bin "$W/dumps/lvm.wfir" "${LUA_FLAGS[@]}" > "$W/dumps/lvm.log" 2>&1; echo "lvm exit $?"
RAD_FLAGS=(--unity-lazy -w -mcx16 -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 '-DBUILD_GIT_HASH="5b0d5f6"' -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103 "-I$INP/raddebugger/src" "-I$INP/raddebugger/build" -I/usr/include/freetype2)
taskset -c 2 "$B" --file "$INP/raddebugger/src/raddbg/raddbg_main.c" --dump-bin "$W/dumps/raddbg.wfir" "${RAD_FLAGS[@]}" > "$W/dumps/raddbg.log" 2>&1; echo "raddbg exit $?"
ls -la "$W/dumps"; sha256sum "$W/dumps/"*.wfir
echo "dumps done"
