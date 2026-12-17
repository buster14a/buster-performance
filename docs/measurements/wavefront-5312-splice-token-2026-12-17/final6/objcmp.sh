#!/bin/bash
# main vs head (#5326): every gated corpus unit compiled by both production drivers; objects must be byte-identical.
set -u
D=/home/david/buster-fast-bench/5312-claude/final6
B=$D/bin
K=~/buster-fast-bench/4961-fable52/corpora
P=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
O=/tmp/5312-claude-objcmp-final6
rm -rf $O; mkdir -p $O
same=0; diff=0; fail=0; bothfail=0
summary() { echo "== $1: $same identical, $diff differ, $fail with different status, $bothfail fail with both (running totals)"; }
cmpone() { # name, then flags...
  local n=$1; shift
  local ok=1
  timeout 30 $B/buster-wf-cc-base "$@" -o $O/b.o > /dev/null 2>&1 || ok=0
  timeout 30 $B/buster-wf-cc-head "$@" -o $O/h.o > /dev/null 2>&1 || ok=$((ok + 2))
  if [ $ok -eq 1 ]; then
    if cmp -s $O/b.o $O/h.o; then same=$((same + 1)); else
      # __DATE__/__TIME__ can tick between the two compiles: try once more
      timeout 30 $B/buster-wf-cc-base "$@" -o $O/b.o > /dev/null 2>&1; timeout 30 $B/buster-wf-cc-head "$@" -o $O/h.o > /dev/null 2>&1
      if cmp -s $O/b.o $O/h.o; then same=$((same + 1)); else diff=$((diff + 1)); echo "DIFFERS $n"; fi
    fi
  elif [ $ok -eq 0 ]; then bothfail=$((bothfail + 1)); echo "both fail $n"
  else fail=$((fail + 1)); echo "status differs $n ($ok)"; fi
}
for f in sqlite3.c shell.c; do cmpone sqlite/$f -c -w -I$P/sqlite $P/sqlite/$f; done
summary sqlite
for f in $K/ctest/*.c; do cmpone ctest/$(basename $f) -c -w $f; done
summary ctest
for f in $K/lua-src/*.c; do [ "$(basename $f)" = luac.c ] && continue; cmpone lua/$(basename $f) -c -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX $f; done
summary lua
M=$P/libc/musl
for f in $(ls $M/src/*/x86_64/*.c $M/src/*/*.c 2>/dev/null); do
  cmpone musl/${f#$M/src/} -c -w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 -I$M/arch/x86_64 -I$M/arch/generic -I$P/musl-generated/obj/src/internal -I$M/src/include -I$M/src/internal -I$P/musl-generated/obj/include -I$M/include $f
done
summary musl
cd $K/rad/raddebugger/build
for u in metagen/metagen_main raddbg_server/raddbg_server_main radbin/radbin_main linker/lnk raddbg/raddbg_main; do
  cmpone rad/$u -c -w -O0 -g -mcx16 -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 '-DBUILD_GIT_HASH="5b0d5f6"' -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103 -nostdinc -I../src -I../local -I../../headers/gui/freetype2 -I../../headers/gui/libpng16 -isystem ../../headers/gui -isystem ../../headers/clang -isystem ../../headers/system ../src/$u.c
done
summary rad

rm -rf $O
