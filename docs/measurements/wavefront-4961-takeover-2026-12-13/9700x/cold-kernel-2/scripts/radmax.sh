#!/usr/bin/env bash
# usage: radmax.sh BIN... : compiles RAD's five unity builds (the rad gate's flags) with each driver at tile target 4096
# and 49152 and prints which ones compile
set -uo pipefail
RR=$HOME/buster-fast-bench/wf-vs-tape-agy/rad/raddebugger-tape-5b0d5f6/raddebugger/build
S=$(mktemp -d /dev/shm/wfrm.XXXXXX); trap 'rm -rf "$S"' EXIT
cd "$RR" || exit 1
for b in "$@"; do
  for u in metagen/metagen_main raddbg_server/raddbg_server_main radbin/radbin_main linker/lnk raddbg/raddbg_main; do
    for t in 4096 49152; do
      if "$b" --tile-target $t -c -w -O0 -mcx16 -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup \
          -Dgnu_printf=printf -DLNX_WM_ICON=1 '-DBUILD_GIT_HASH="5b0d5f6"' \
          -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103 -nostdinc -I../src -I../local \
          -I../../headers/gui/freetype2 -I../../headers/gui/libpng16 -isystem ../../headers/gui \
          -isystem ../../headers/clang -isystem ../../headers/system "../src/$u.c" -o "$S/x.o" 2> "$S/err"; then
        r=ok
      else
        r="FAIL($(tail -c 120 "$S/err" | tr '\n' ' '))"
      fi
      printf "%-28s %-34s t=%-6s %s\n" "$(basename "$(dirname "$b")")" "$u" "$t" "$r"
    done
  done
done
