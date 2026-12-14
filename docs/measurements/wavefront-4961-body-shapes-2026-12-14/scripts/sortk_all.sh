#!/usr/bin/env bash
set -uo pipefail
ROOT="$HOME/buster-fast-bench/4961-memo-claude"
CLANG="$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang"
C=/var/lib/buster-9700x/corpora/preprocessor-391e729af658/sqlite
RAD="$HOME/buster-fast-bench/4961-neon/corpora/rad/raddebugger/build"
LUA="$HOME/buster-fast-bench/4961-neon/corpora/lua-5.4.8/src"
S="$ROOT/src/sortk"
mkdir -p "$ROOT/bin/sortk" "$ROOT/out/sort-keys"
"$CLANG" -O3 -g -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror -DBUSTER_WF_FLAT=0 -DBUSTER_WF_SORT_CENSUS=1 -D_exit=exit -I"$S/src" "$S/tools/wavefront/wf_driver.c" -o "$ROOT/bin/sortk/buster-wf-sort" -lm
"$CLANG" -O3 -g -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror -DBUSTER_WF_FLAT=0 -I"$S/src" "$S/tools/wavefront/wf_driver.c" -o "$ROOT/bin/sortk/buster-wf-plain" -lm
"$ROOT/bin/sortk/buster-wf-plain" -c -w -I$C $C/sqlite3.c -o /dev/shm/memo_skp.o
WF_SU_PASSES=c "$ROOT/bin/sortk/buster-wf-sort" -c -w -I$C $C/sqlite3.c -o /dev/shm/memo_sks.o > /dev/null 2>&1
if cmp -s /dev/shm/memo_skp.o /dev/shm/memo_sks.o; then echo "sqlite3.o identical with the census" > "$ROOT/out/sort-keys/cmp.txt"; else echo "sqlite3.o DIFFERS" > "$ROOT/out/sort-keys/cmp.txt"; fi
rm -f /dev/shm/memo_skp.o /dev/shm/memo_sks.o
"$ROOT/sortk.sh" sqlite 5 -- -c -w -I$C $C/sqlite3.c
"$ROOT/sortk.sh" shell 3 -- -c -w -I$C $C/shell.c
RAD_FLAGS=(-c -w -O0 -g -mcx16 -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 "-DBUILD_GIT_HASH=\"5b0d5f6\"" -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103 -nostdinc -I../src -I../local -I../../headers/gui/freetype2 -I../../headers/gui/libpng16 -isystem ../../headers/gui -isystem ../../headers/clang -isystem ../../headers/system)
(cd "$RAD" && "$ROOT/sortk.sh" raddbg 3 -- "${RAD_FLAGS[@]}" ../src/raddbg/raddbg_main.c)
taskset -c 2 "$ROOT/bin/sortk/buster-wf-plain" --perf-stages 3 $C/sqlite3.c /dev/shm/memo_sk.o -w -I$C > "$ROOT/out/sort-keys/stages_sqlite_plain.txt" 2>&1; rm -f /dev/shm/memo_sk.o
cat "$ROOT/out/sort-keys/cmp.txt"
