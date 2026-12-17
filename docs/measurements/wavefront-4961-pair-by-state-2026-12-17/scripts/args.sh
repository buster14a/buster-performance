# Sourced. args_for CORPUS ARM_TAG: sets ARGS (the compile's arguments, as #5212's ab_7.sh gave them) and WFB_C (wf_bench -C for batches).
CORP=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
AGY=~/buster-fast-bench/wf-ceiling-agy
RAD="$AGY/corpora/rad/raddebugger"
HDR="$AGY/corpora/rad/headers"
TMP=/dev/shm/wf5266
mapfile -t LUA_FILES < "$AGY/corpora/lua33.list"
mapfile -t MUSL_FILES < "$AGY/corpora/musl1336.list"
RADF=(-O0 -c -D_GNU_SOURCE -DBUILD_DEBUG=0 -DBUILD_GIT_HASH=0 -DBUILD_GIT_HASH_FULL=0 -I"$RAD/src" -I"$HDR/clang" -I"$HDR/gui" -I"$HDR/system")
args_for() {
  local t="$2"
  WFB_C=()
  case "$1" in
  sqlite) ARGS=(-O0 -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION "$CORP/sqlite/sqlite3.c" -o "$TMP/sq_$t.o") ;;
  shell) ARGS=(-O0 -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION -I"$CORP/sqlite" "$CORP/sqlite/shell.c" -o "$TMP/sh_$t.o") ;;
  raddbg) ARGS=(-O0 -c -D_GNU_SOURCE -DBUILD_CLI=0 -DBUILD_DEBUG=0 -DBUILD_GIT_HASH=0 -DBUILD_GIT_HASH_FULL=0 '-DBUILD_TITLE_STRING_LITERAL="raddbg"' -I"$RAD/src" -I"$HDR/clang" -I"$HDR/gui" -I"$HDR/system" "$RAD/src/raddbg/raddbg_main.c" -o "$TMP/rad_$t.o") ;;
  radbin) ARGS=(-O0 -c -D_GNU_SOURCE -DBUILD_CLI=1 -DBUILD_DEBUG=0 -DBUILD_GIT_HASH=0 -DBUILD_GIT_HASH_FULL=0 '-DBUILD_TITLE_STRING_LITERAL="radbin"' -I"$RAD/src" -I"$HDR/clang" -I"$HDR/gui" -I"$HDR/system" "$RAD/src/radbin/radbin_main.c" -o "$TMP/rb_$t.o") ;;
  lnk) ARGS=(-O0 -c -D_GNU_SOURCE -DBUILD_CLI=1 -DBUILD_DEBUG=0 -DBUILD_GIT_HASH=0 -DBUILD_GIT_HASH_FULL=0 '-DBUILD_TITLE_STRING_LITERAL="radlink"' -I"$RAD/src" -I"$HDR/clang" -I"$HDR/gui" -I"$HDR/system" "$RAD/src/linker/lnk.c" -o "$TMP/lnk_$t.o") ;;
  lua) ARGS=(-w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c "${LUA_FILES[@]}"); WFB_C=(-C "$TMP/lua") ;;
  musl) ARGS=(-w -std=c99 -D_XOPEN_SOURCE=700 -I"$CORP/libc/musl/arch/x86_64" -I"$CORP/libc/musl/arch/generic" -I"$CORP/musl-generated/obj/src/internal" -I"$CORP/libc/musl/src/include" -I"$CORP/libc/musl/src/internal" -I"$CORP/musl-generated/obj/include" -I"$CORP/libc/musl/include" -c "${MUSL_FILES[@]}"); WFB_C=(-C "$TMP/musl") ;;
  esac
}
