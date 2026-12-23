# corp.sh: the units that the optimizing driver compiles, one process each
D="$HOME/buster-fast-bench/spmd-s1"; CORP=/var/lib/buster-9700x/corpora/preprocessor-391e729af658; IN="$D/inputs"; T=/dev/shm/spmd-s1
CLANG_RES=$(echo $HOME/.cache/buster/benchpress-clang/*/lib/clang/23 | cut -d' ' -f1)
RADF=(-c -w -O2 -mcx16 -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 '-DBUILD_GIT_HASH="5b0d5f6"' -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103 -nostdinc -I"$IN/raddebugger/src" -I/usr/include/freetype2 -I/usr/include/libpng16 -isystem "$CLANG_RES/include" -isystem /usr/include/x86_64-linux-gnu -isystem /usr/include)
mapfile -t LUA_FILES < <(ls "$IN"/lua/src/*.c | grep -v -e '/luac\.c$')
mkdir -p "$T/lua"
args_for() {
  RUNDIR="$T"
  case "$1" in
  sqlite) ARGS=(-O2 -w -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION "$CORP/sqlite/sqlite3.c" -o "$2") ;;
  radbin) ARGS=("${RADF[@]}" "$IN/raddebugger/src/radbin/radbin_main.c" -o "$2") ;;
  lnk) ARGS=("${RADF[@]}" "$IN/raddebugger/src/linker/lnk.c" -o "$2") ;;
  raddbg) ARGS=("${RADF[@]}" "$IN/raddebugger/src/raddbg/raddbg_main.c" -o "$2") ;;
  lua) ARGS=(-O2 -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c "${LUA_FILES[@]}"); RUNDIR="$T/lua" ;;
  esac
}
