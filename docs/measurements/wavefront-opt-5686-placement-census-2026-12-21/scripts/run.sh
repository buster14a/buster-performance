#!/usr/bin/env bash
# Reproduce buster#5686's placement census (any host with the AVX-512 host ISA; no timing is taken).
# usage: run.sh BUSTER_CHECKOUT INPUTS OUT
#   BUSTER_CHECKOUT: buster at e5323c4bbd6e (census tool and wf_opt_b2_test); the dumps come from 61e506226c9f
#   INPUTS: tools/ci/fetch-wavefront.sh's layout (corpus/, lua/, raddebugger/)
set -euo pipefail
B=$(cd "$1" && pwd); I=$(cd "$2" && pwd); O=$3; here=$(cd "$(dirname "$0")" && pwd)
mkdir -p "$O"
git -C "$B" worktree add --detach "$O/b61" 61e506226c9f
(cd "$O/b61" && clang -std=c17 -O3 -march=native -fno-strict-aliasing -Wno-unused-function -Isrc -Itools/wavefront tools/wavefront/wf_opt_b1_test.c -o "$O/b1_61e5" -lm)
(cd "$B" && clang -std=c17 -O3 -march=native -fno-strict-aliasing -Wno-unused-function -Isrc -Itools/wavefront tools/wavefront/wf_opt_b2_test.c -o "$O/b2_main")
(cd "$B" && clang -std=c17 -O2 -march=native -fno-strict-aliasing -Wno-unused-function -Isrc -Itools/wavefront "$here/place_census.c" -o "$O/place_census" -lm)
"$O/b1_61e5" --file "$I/corpus/sqlite/sqlite3.c" --dump-bin "$O/sqlite3.wfir" -w "-I$I/corpus/sqlite" -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION
"$O/b1_61e5" --file "$I/lua/src/lvm.c" --dump-bin "$O/lvm.wfir" -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX
mkdir -p "$I/raddebugger/build"
"$O/b1_61e5" --file "$I/raddebugger/src/raddbg/raddbg_main.c" --dump-bin "$O/raddbg.wfir" --unity-lazy -w -mcx16 -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 '-DBUILD_GIT_HASH="5b0d5f6"' -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103 "-I$I/raddebugger/src" "-I$I/raddebugger/build" -I/usr/include/freetype2
sha256sum "$O"/*.wfir
for d in sqlite3 lvm raddbg; do
    w=$("$O/b2_main" --dump "$O/$d.wfir" --kernel all --verify --iters 1 | grep -o 'w_mops=[0-9]*' | cut -d= -f2 | head -1)
    "$O/place_census" "$O/$d.wfir" "$w" > "$O/census_$d.txt"
done
