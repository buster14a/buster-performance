# Sourced by Step 0 sweep scripts. Exact flags matching wavefront-4961-ceiling-review-2026-12-17/scripts/corp.sh
CORP=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
RAD="$HOME/buster-fast-bench/wf-ceiling-agy/corpora/rad/raddebugger"
HDR="$HOME/buster-fast-bench/wf-ceiling-agy/corpora/rad/headers"
mapfile -t LUA_FILES < "$HOME/buster-fast-bench/wf-ceiling-agy/corpora/lua33.list"
mapfile -t MUSL_FILES < "$HOME/buster-fast-bench/wf-ceiling-agy/corpora/musl1336.list"
RADF=(-O0 -c -D_GNU_SOURCE -DBUILD_DEBUG=0 -DBUILD_GIT_HASH=0 -DBUILD_GIT_HASH_FULL=0 -I"$RAD/src" -I"$HDR/clang" -I"$HDR/gui" -I"$HDR/system")
RADF_PS=(-D_GNU_SOURCE -DBUILD_DEBUG=0 -DBUILD_GIT_HASH=0 -DBUILD_GIT_HASH_FULL=0 -I"$RAD/src" -I"$HDR/clang" -I"$HDR/gui" -I"$HDR/system")
MUSL_INC=(-w -std=c99 -D_XOPEN_SOURCE=700 -I"$CORP/libc/musl/arch/x86_64" -I"$CORP/libc/musl/arch/generic" -I"$CORP/musl-generated/obj/src/internal" -I"$CORP/libc/musl/src/include" -I"$CORP/libc/musl/src/internal" -I"$CORP/musl-generated/obj/include" -I"$CORP/libc/musl/include")
LUA_FLAGS=(-w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX)

TARGETS=(49152 24576 16384 8192 4096 2048)

args_cc_for() {
  local c="$1" outdir="$2"
  case "$c" in
    sqlite)
      ARGS=(-O0 -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION "$CORP/sqlite/sqlite3.c" -o "$outdir/o.o")
      RUNDIR="$outdir"; mkdir -p "$RUNDIR" ;;
    raddbg)
      ARGS=("${RADF[@]}" -DBUILD_CLI=0 '-DBUILD_TITLE_STRING_LITERAL="raddbg"' "$RAD/src/raddbg/raddbg_main.c" -o "$outdir/o.o")
      RUNDIR="$outdir"; mkdir -p "$RUNDIR" ;;
    radbin)
      ARGS=("${RADF[@]}" -DBUILD_CLI=1 '-DBUILD_TITLE_STRING_LITERAL="radbin"' "$RAD/src/radbin/radbin_main.c" -o "$outdir/o.o")
      RUNDIR="$outdir"; mkdir -p "$RUNDIR" ;;
    lnk)
      ARGS=("${RADF[@]}" -DBUILD_CLI=1 '-DBUILD_TITLE_STRING_LITERAL="radlink"' "$RAD/src/linker/lnk.c" -o "$outdir/o.o")
      RUNDIR="$outdir"; mkdir -p "$RUNDIR" ;;
    lua)
      ARGS=("${LUA_FLAGS[@]}" -c "${LUA_FILES[@]}")
      RUNDIR="$outdir/lua"; mkdir -p "$RUNDIR" ;;
    musl)
      ARGS=("${MUSL_INC[@]}" -c "${MUSL_FILES[@]}")
      RUNDIR="$outdir/musl"; mkdir -p "$RUNDIR" ;;
  esac
}

args_ps_for() {
  local c="$1"
  case "$c" in
    sqlite)
      PS_SRC="$CORP/sqlite/sqlite3.c"
      PS_FLAGS=(-DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION) ;;
    raddbg)
      PS_SRC="$RAD/src/raddbg/raddbg_main.c"
      PS_FLAGS=("${RADF_PS[@]}" -DBUILD_CLI=0 '-DBUILD_TITLE_STRING_LITERAL="raddbg"') ;;
    radbin)
      PS_SRC="$RAD/src/radbin/radbin_main.c"
      PS_FLAGS=("${RADF_PS[@]}" -DBUILD_CLI=1 '-DBUILD_TITLE_STRING_LITERAL="radbin"') ;;
    lnk)
      PS_SRC="$RAD/src/linker/lnk.c"
      PS_FLAGS=("${RADF_PS[@]}" -DBUILD_CLI=1 '-DBUILD_TITLE_STRING_LITERAL="radlink"') ;;
    lua_lvm)
      PS_SRC="$HOME/buster-fast-bench/wf-ceiling-agy/corpora/lua/lua-5.4.8/src/lvm.c"
      PS_FLAGS=("${LUA_FLAGS[@]}") ;;
    musl_vfprintf)
      PS_SRC="$CORP/libc/musl/src/stdio/vfprintf.c"
      PS_FLAGS=("${MUSL_INC[@]}") ;;
  esac
}

log_load() {
  echo "=== $1 $(date -u +%Y-%m-%dT%H:%M:%SZ) ==="
  cat /proc/loadavg
  ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 8
}
