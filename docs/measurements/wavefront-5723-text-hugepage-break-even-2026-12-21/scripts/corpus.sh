# Sourced: args_for CORPUS sets ARGS and RUNDIR under $OUT.
W=$HOME/buster-fast-bench/5723-opencode-deepseek
IN=$W/inputs
CORP=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
CLANG_RES=$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/lib/clang/23
RADF=(-c -w -O0 -mcx16 -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 '-DBUILD_GIT_HASH="5b0d5f6"' -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103 -nostdinc -I"$IN/raddebugger/src" -I/usr/include/freetype2 -I/usr/include/libpng16 -isystem "$CLANG_RES/include" -isystem /usr/include/x86_64-linux-gnu -isystem /usr/include)
MUSLF=(-w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 -I"$CORP/libc/musl/arch/x86_64" -I"$CORP/libc/musl/arch/generic" -I"$CORP/musl-generated/obj/src/internal" -I"$CORP/libc/musl/src/include" -I"$CORP/libc/musl/src/internal" -I"$CORP/musl-generated/obj/include" -I"$CORP/libc/musl/include" -c)
LUAF=(-w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c)
args_for() {
  RUNDIR="$OUT"
  case "$1" in
  intx) ARGS=(-c "$W/small/intx.c" -o "$OUT/o.o") ;;
  hello) ARGS=(-c "$W/small/hello.c" -o "$OUT/o.o") ;;
  sqlite) ARGS=(-c -w -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION "$CORP/sqlite/sqlite3.c" -o "$OUT/o.o") ;;
  shell) ARGS=(-c -w -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION -I"$CORP/sqlite" "$CORP/sqlite/shell.c" -o "$OUT/o.o") ;;
  raddbg) ARGS=("${RADF[@]}" "$IN/raddebugger/src/raddbg/raddbg_main.c" -o "$OUT/o.o") ;;
  radbin) ARGS=("${RADF[@]}" "$IN/raddebugger/src/radbin/radbin_main.c" -o "$OUT/o.o") ;;
  lnk) ARGS=("${RADF[@]}" "$IN/raddebugger/src/linker/lnk.c" -o "$OUT/o.o") ;;
  lvm) ARGS=("${LUAF[@]}" "$IN/lua/src/lvm.c" -o "$OUT/o.o") ;;
  lua) mapfile -t LUA_FILES < "$IN/lua33.list"; ARGS=("${LUAF[@]}" "${LUA_FILES[@]}"); RUNDIR="$OUT/lua"; mkdir -p "$RUNDIR" ;;
  musl) mapfile -t MUSL_FILES < "$IN/musl1336.list"; ARGS=("${MUSLF[@]}" "${MUSL_FILES[@]}"); RUNDIR="$OUT/musl"; mkdir -p "$RUNDIR" ;;
  *) echo "unknown corpus $1" >&2; return 2 ;;
  esac
}
# Approximate run counts for a ~1-2 s spawn loop per arm sample.
runs_for() {
  case "$1" in
  intx) echo 2000 ;; hello) echo 1000 ;; lvm) echo 150 ;; shell) echo 80 ;;
  sqlite) echo 30 ;; radbin) echo 25 ;; lnk) echo 20 ;; raddbg) echo 8 ;;
  lua) echo 25 ;; musl) echo 10 ;; *) echo 20 ;;
  esac
}
