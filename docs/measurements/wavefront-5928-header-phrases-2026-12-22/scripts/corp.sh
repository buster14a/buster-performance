# Sourced: args_for CORPUS OBJECT sets ARGS (and RUNDIR for batches, whose objects are written in the run directory).
ROOT="$HOME/buster-fast-bench/4961-ceiling-claude"
CORP=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
IN="$ROOT/inputs"
CLANG_DIR=$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378
CLANG="$CLANG_DIR/bin/clang"
CLANG_RES="$CLANG_DIR/lib/clang/23"
RADF=(-c -w -O0 -mcx16 -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 '-DBUILD_GIT_HASH="5b0d5f6"' -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103 -nostdinc -I"$IN/raddebugger/src" -I/usr/include/freetype2 -I/usr/include/libpng16 -isystem "$CLANG_RES/include" -isystem /usr/include/x86_64-linux-gnu -isystem /usr/include)
mapfile -t LUA_FILES < <(ls "$IN"/lua/src/*.c | grep -v -e '/luac\.c$')
mapfile -t MUSL_FILES < "$ROOT/musl1336.list"
T=/dev/shm/4961-ceiling-claude; mkdir -p "$T"
args_for() {
  RUNDIR="$T"
  case "$1" in
  sqlite) ARGS=(-O0 -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION "$CORP/sqlite/sqlite3.c" -o "$2") ;;
  shell) ARGS=(-O0 -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION -I"$CORP/sqlite" "$CORP/sqlite/shell.c" -o "$2") ;;
  raddbg) ARGS=("${RADF[@]}" "$IN/raddebugger/src/raddbg/raddbg_main.c" -o "$2") ;;
  radbin) ARGS=("${RADF[@]}" "$IN/raddebugger/src/radbin/radbin_main.c" -o "$2") ;;
  lnk) ARGS=("${RADF[@]}" "$IN/raddebugger/src/linker/lnk.c" -o "$2") ;;
  lua) ARGS=(-w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c "${LUA_FILES[@]}"); RUNDIR="$T/lua"; mkdir -p "$RUNDIR" ;;
  musl) ARGS=(-w -std=c99 -D_XOPEN_SOURCE=700 -I"$CORP/libc/musl/arch/x86_64" -I"$CORP/libc/musl/arch/generic" -I"$CORP/musl-generated/obj/src/internal" -I"$CORP/libc/musl/src/include" -I"$CORP/libc/musl/src/internal" -I"$CORP/musl-generated/obj/include" -I"$CORP/libc/musl/include" -c "${MUSL_FILES[@]}"); RUNDIR="$T/musl"; mkdir -p "$RUNDIR" ;;
  *) echo "unknown corpus $1" >&2; return 2 ;;
  esac
}
