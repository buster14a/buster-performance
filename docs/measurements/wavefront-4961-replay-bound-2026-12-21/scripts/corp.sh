# Sourced: args_for CORPUS OBJECT sets ARGS.
# sqlite and shell: the commands of wavefront-4961-ceiling-review-2026-12-17's corp.sh.
# RAD: the flags of ~/buster-fast-bench/5673-claude/corp.sh, on this directory's copy of its inputs (raddebugger 5b0d5f6).
ROOT="$HOME/buster-fast-bench/replay-main-claude"
CORP=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
IN="$ROOT/inputs"
CLANG_RES=$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/lib/clang/23
RADF=(-c -w -O0 -mcx16 -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 '-DBUILD_GIT_HASH="5b0d5f6"' -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103 -nostdinc -I"$IN/raddebugger/src" -I/usr/include/freetype2 -I/usr/include/libpng16 -isystem "$CLANG_RES/include" -isystem /usr/include/x86_64-linux-gnu -isystem /usr/include)
args_for() {
  case "$1" in
  sqlite) ARGS=(-O0 -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION "$CORP/sqlite/sqlite3.c" -o "$2") ;;
  shell) ARGS=(-O0 -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION -I"$CORP/sqlite" "$CORP/sqlite/shell.c" -o "$2") ;;
  raddbg) ARGS=("${RADF[@]}" "$IN/raddebugger/src/raddbg/raddbg_main.c" -o "$2") ;;
  radbin) ARGS=("${RADF[@]}" "$IN/raddebugger/src/radbin/radbin_main.c" -o "$2") ;;
  lnk) ARGS=("${RADF[@]}" "$IN/raddebugger/src/linker/lnk.c" -o "$2") ;;
  *) echo "unknown corpus $1" >&2; return 2 ;;
  esac
}
