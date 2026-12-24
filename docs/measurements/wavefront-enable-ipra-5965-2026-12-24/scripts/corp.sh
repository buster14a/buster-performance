# Sourced by 5965-agy scripts.
ROOT="$HOME/buster-fast-bench/5965-agy"
IN="$ROOT/inputs"
CORP="$IN/corpus"
CLANG_DIR="$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378"
CLANG="$CLANG_DIR/bin/clang"
CLANG_RES="$CLANG_DIR/lib/clang/23"
RADF=(-c -w -O0 -mcx16 -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 '-DBUILD_GIT_HASH="5b0d5f6"' -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103 -nostdinc -I"$IN/raddebugger/src" -I"$IN/raddebugger/local" -I/usr/include/freetype2 -I/usr/include/libpng16 -isystem "$CLANG_RES/include" -isystem /usr/include/x86_64-linux-gnu -isystem /usr/include)
T="/dev/shm/5965-agy"
mkdir -p "$T"

if [ -d "$IN/lua/src" ]; then
  mapfile -t LUA_FILES < <(LC_ALL=C ls "$IN"/lua/src/*.c | grep -v -e '/luac\.c$')
fi
if [ -f "$ROOT/musl1336.list" ]; then
  mapfile -t MUSL_FILES < "$ROOT/musl1336.list"
fi

args_for() {
  RUNDIR="$T"
  case "$1" in
  sqlite) ARGS=(-w -O0 -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION -I"$CORP/sqlite" "$CORP/sqlite/sqlite3.c" -o "$2") ;;
  shell) ARGS=(-w -O0 -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION -I"$CORP/sqlite" "$CORP/sqlite/shell.c" -o "$2") ;;
  raddbg) ARGS=("${RADF[@]}" "$IN/raddebugger/src/raddbg/raddbg_main.c" -o "$2") ;;
  radbin) ARGS=("${RADF[@]}" "$IN/raddebugger/src/radbin/radbin_main.c" -o "$2") ;;
  lnk) ARGS=("${RADF[@]}" "$IN/raddebugger/src/linker/lnk.c" -o "$2") ;;
  lua) ARGS=(-w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c "${LUA_FILES[@]}"); RUNDIR="$T/lua"; mkdir -p "$RUNDIR" ;;
  musl) ARGS=(-w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 -I"$CORP/libc/musl/arch/x86_64" -I"$CORP/libc/musl/arch/generic" -I"$CORP/musl-generated/obj/src/internal" -I"$CORP/libc/musl/src/include" -I"$CORP/libc/musl/src/internal" -I"$CORP/musl-generated/obj/include" -I"$CORP/libc/musl/include" -c "${MUSL_FILES[@]}"); RUNDIR="$T/musl"; mkdir -p "$RUNDIR" ;;
  *) echo "unknown corpus $1" >&2; return 2 ;;
  esac
}
