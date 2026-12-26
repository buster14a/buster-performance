#!/bin/bash
set -euo pipefail
root=$PWD
d=$1
sql=$W/inputs/corpus/sqlite
"$d/wf_opt_b1_test" --file "$sql/sqlite3.c" --require-fn sqlite3VdbeExec --require-fn yy_reduce --min-cov 90 --dump-bin "$d/sqlite3.wfir" -w -I"$sql" -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION
"$d/wf_opt_b1_test" --file "$W/inputs/lua/src/lvm.c" --require-fn luaV_execute --min-cov 90 --dump-bin "$d/lvm.wfir" -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX
cd "$W/inputs/raddebugger/build"
"$d/wf_opt_b1_test" --file ../src/raddbg/raddbg_main.c --dump-bin "$d/raddbg.wfir" --unity-lazy -w -mcx16 -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 '-DBUILD_GIT_HASH="5b0d5f6"' -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103 -nostdinc -I../src -I../local $(pkg-config --cflags freetype2) -isystem "$(clang -print-resource-dir)/include" -isystem /usr/include/x86_64-linux-gnu -isystem /usr/include
cd "$root"
sha256sum "$d"/*.wfir
