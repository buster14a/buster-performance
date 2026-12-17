# Sourced: args_for_mode <corpus> <mode: local_tmpfs | local_local | tmpfs_tmpfs>
args_for_mode() {
  local c="$1"
  local m="$2"
  local CORP RAD HDR_CLANG HDR_GUI HDR_SYS LUA_LIST MUSL_LIST OUT
  if [ "$m" = "tmpfs_tmpfs" ]; then
    local TC=/dev/shm/census-5284/corpora
    CORP="$TC/musl"
    RAD="$TC/rad/raddebugger"
    HDR_CLANG="$TC/hdr/clang"
    HDR_GUI="$TC/hdr/usr_include"
    HDR_SYS="$TC/hdr/usr_include"
    LUA_LIST="$TC/lua33.list"
    MUSL_LIST="$TC/musl1336.list"
    OUT=/dev/shm/census-5284/out_tmpfs_ovw
  else
    CORP=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
    RAD=/home/david/buster-fast-bench/wf-ceiling-agy/corpora/rad/raddebugger
    HDR_CLANG=/home/david/buster-fast-bench/wf-ceiling-agy/corpora/rad/headers/clang
    HDR_GUI=/home/david/buster-fast-bench/wf-ceiling-agy/corpora/rad/headers/gui
    HDR_SYS=/home/david/buster-fast-bench/wf-ceiling-agy/corpora/rad/headers/system
    LUA_LIST=/home/david/buster-fast-bench/wf-ceiling-agy/corpora/lua33.list
    MUSL_LIST=/home/david/buster-fast-bench/wf-ceiling-agy/corpora/musl1336.list
    if [ "$m" = "local_local" ]; then
      OUT=/home/david/buster-fast-bench/census-5284/out_local_ovw
    else
      OUT=/dev/shm/census-5284/out_ovw
    fi
  fi
  mapfile -t LUA_FILES < "$LUA_LIST"
  mapfile -t MUSL_FILES < "$MUSL_LIST"
  local RADF=(
    -c -w -O0 -g -mcx16
    -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES
    -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1
    '-DBUILD_GIT_HASH="5b0d5f6"'
    -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103
    -nostdinc
    -I"$RAD/src" -I"$RAD/local"
    -I"$HDR_GUI/freetype2" -I"$HDR_GUI/libpng16"
    -isystem "$HDR_GUI" -isystem "$HDR_CLANG" -isystem "$HDR_SYS"
  )
  case "$c" in
  raddbg)
    mkdir -p "$OUT/raddbg"
    ARGS=("${RADF[@]}" "$RAD/src/raddbg/raddbg_main.c" -o "$OUT/raddbg/raddbg.o")
    RUNDIR="$OUT/raddbg"
    ;;
  radbin)
    mkdir -p "$OUT/radbin"
    ARGS=("${RADF[@]}" "$RAD/src/radbin/radbin_main.c" -o "$OUT/radbin/radbin.o")
    RUNDIR="$OUT/radbin"
    ;;
  lnk)
    mkdir -p "$OUT/lnk"
    ARGS=("${RADF[@]}" "$RAD/src/linker/lnk.c" -o "$OUT/lnk/lnk.o")
    RUNDIR="$OUT/lnk"
    ;;
  lua)
    mkdir -p "$OUT/lua"
    if [ "$m" = "tmpfs_tmpfs" ]; then
      ARGS=(-w -std=gnu99 -nostdinc -isystem "$HDR_CLANG" -isystem "$HDR_SYS" -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c "${LUA_FILES[@]}")
    else
      ARGS=(-w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c "${LUA_FILES[@]}")
    fi
    RUNDIR="$OUT/lua"
    ;;
  musl)
    mkdir -p "$OUT/musl"
    ARGS=(-w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 -I"$CORP/libc/musl/arch/x86_64" -I"$CORP/libc/musl/arch/generic" -I"$CORP/musl-generated/obj/src/internal" -I"$CORP/libc/musl/src/include" -I"$CORP/libc/musl/src/internal" -I"$CORP/musl-generated/obj/include" -I"$CORP/libc/musl/include" -c "${MUSL_FILES[@]}")
    RUNDIR="$OUT/musl"
    ;;
  esac
}
