# Sourced: sets RUNDIR and ARGS for corpus $1 with outputs under $TMP.
WORK="$HOME/buster-fast-bench/census-facts-01TiDLns"
BIN="$WORK/bin"
CORP="/var/lib/buster-9700x/corpora/preprocessor-391e729af658"
IN="$WORK/inputs"
CLANG="$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang"
set_corpus() {
  local corpus="$1"
  case "$corpus" in
    sqlite3)
      RUNDIR="$TMP"; ARGS=(-O0 -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION "$CORP/sqlite/sqlite3.c" -o "$TMP/out.o") ;;
    raddbg)
      RUNDIR="$IN/raddebugger/build"; mkdir -p "$RUNDIR"
      read -r -a FT <<< "$(pkg-config --cflags freetype2)"
      RES="$("$CLANG" -print-resource-dir)"
      ARGS=(-c -w -O0 -mcx16 -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 '-DBUILD_GIT_HASH="5b0d5f6"' -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103 -nostdinc -I../src -I../local "${FT[@]}" -isystem "$RES/include" -isystem /usr/include/x86_64-linux-gnu -isystem /usr/include ../src/raddbg/raddbg_main.c -o "$TMP/out.o") ;;
    lua33)
      RUNDIR="$TMP/lua"; mkdir -p "$RUNDIR"
      mapfile -t LUA_FILES < <(ls "$IN/lua/src"/*.c | grep -v -E '/(lua|luac)\.c$' | sort)
      ARGS=(-w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c "${LUA_FILES[@]}") ;;
    musl1336)
      RUNDIR="$TMP/musl"; mkdir -p "$RUNDIR"
      mapfile -t MUSL_FILES < "$WORK/musl1336.list"
      ARGS=(-w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 -I"$CORP/libc/musl/arch/x86_64" -I"$CORP/libc/musl/arch/generic" -I"$CORP/musl-generated/obj/src/internal" -I"$CORP/libc/musl/src/include" -I"$CORP/libc/musl/src/internal" -I"$CORP/musl-generated/obj/include" -I"$CORP/libc/musl/include" -c "${MUSL_FILES[@]}") ;;
    *) echo "unknown corpus $corpus" >&2; return 2 ;;
  esac
}
