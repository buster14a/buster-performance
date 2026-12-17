# Sourced: defines CC_ARGS_<corpus> arrays and run dirs. Needs $OUT.
CORP=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
RAD=~/buster-fast-bench/wf-ceiling-agy/corpora/rad/raddebugger
HDR=~/buster-fast-bench/wf-ceiling-agy/corpora/rad/headers
mapfile -t LUA_FILES < ~/buster-fast-bench/wf-ceiling-agy/corpora/lua33.list
mapfile -t MUSL_FILES < ~/buster-fast-bench/wf-ceiling-agy/corpora/musl1336.list
RADF=(-O0 -c -D_GNU_SOURCE -DBUILD_DEBUG=0 -DBUILD_GIT_HASH=0 -DBUILD_GIT_HASH_FULL=0 -I"$RAD/src" -I"$HDR/clang" -I"$HDR/gui" -I"$HDR/system")
args_for() {
  case "$1" in
  sqlite) ARGS=(-O0 -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION "$CORP/sqlite/sqlite3.c" -o "$OUT/o.o"); RUNDIR="$OUT" ;;
  shell) ARGS=(-O0 -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION -I"$CORP/sqlite" "$CORP/sqlite/shell.c" -o "$OUT/o.o"); RUNDIR="$OUT" ;;
  raddbg) ARGS=("${RADF[@]}" -DBUILD_CLI=0 '-DBUILD_TITLE_STRING_LITERAL="raddbg"' "$RAD/src/raddbg/raddbg_main.c" -o "$OUT/o.o"); RUNDIR="$OUT" ;;
  radbin) ARGS=("${RADF[@]}" -DBUILD_CLI=1 '-DBUILD_TITLE_STRING_LITERAL="radbin"' "$RAD/src/radbin/radbin_main.c" -o "$OUT/o.o"); RUNDIR="$OUT" ;;
  lnk) ARGS=("${RADF[@]}" -DBUILD_CLI=1 '-DBUILD_TITLE_STRING_LITERAL="radlink"' "$RAD/src/linker/lnk.c" -o "$OUT/o.o"); RUNDIR="$OUT" ;;
  lua) ARGS=(-w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c "${LUA_FILES[@]}"); RUNDIR="$OUT/lua"; mkdir -p "$RUNDIR" ;;
  musl) ARGS=(-w -std=c99 -D_XOPEN_SOURCE=700 -I"$CORP/libc/musl/arch/x86_64" -I"$CORP/libc/musl/arch/generic" -I"$CORP/musl-generated/obj/src/internal" -I"$CORP/libc/musl/src/include" -I"$CORP/libc/musl/src/internal" -I"$CORP/musl-generated/obj/include" -I"$CORP/libc/musl/include" -c "${MUSL_FILES[@]}"); RUNDIR="$OUT/musl"; mkdir -p "$RUNDIR" ;;
  esac
}
