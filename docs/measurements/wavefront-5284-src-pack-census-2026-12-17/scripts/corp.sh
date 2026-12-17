# Sourced: defines ARGS and RUNDIR for corpus $1 with output dir $OUT
# Exact official wf_gates.c flags at origin/main e994f006
CORP=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
RAD=/home/david/buster-fast-bench/wf-ceiling-agy/corpora/rad/raddebugger
HDR=/home/david/buster-fast-bench/wf-ceiling-agy/corpora/rad/headers
mapfile -t LUA_FILES < /home/david/buster-fast-bench/wf-ceiling-agy/corpora/lua33.list
mapfile -t MUSL_FILES < /home/david/buster-fast-bench/wf-ceiling-agy/corpora/musl1336.list
RADF=(
  -c -w -O0 -g -mcx16
  -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES
  -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1
  '-DBUILD_GIT_HASH="5b0d5f6"'
  -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103
  -nostdinc
  -I"$RAD/src" -I"$RAD/local"
  -I"$HDR/gui/freetype2" -I"$HDR/gui/libpng16"
  -isystem "$HDR/gui" -isystem "$HDR/clang" -isystem "$HDR/system"
)

args_for() {
  local c="$1"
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
    ARGS=(-w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c "${LUA_FILES[@]}")
    RUNDIR="$OUT/lua"
    ;;
  musl)
    mkdir -p "$OUT/musl"
    ARGS=(-w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 -I"$CORP/libc/musl/arch/x86_64" -I"$CORP/libc/musl/arch/generic" -I"$CORP/musl-generated/obj/src/internal" -I"$CORP/libc/musl/src/include" -I"$CORP/libc/musl/src/internal" -I"$CORP/musl-generated/obj/include" -I"$CORP/libc/musl/include" -c "${MUSL_FILES[@]}")
    RUNDIR="$OUT/musl"
    ;;
  esac
}
