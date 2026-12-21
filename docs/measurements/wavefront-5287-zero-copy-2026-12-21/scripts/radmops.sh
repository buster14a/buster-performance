#!/bin/bash
# usage: radmops.sh WF  -> prints mops/.text per RAD unit
I=/tmp/claude-0/s/216653275778/scratchpad/wf-inputs/raddebugger
cd $I/build 2>/dev/null || { mkdir -p $I/build; cd $I/build; }
RD=$(clang -print-resource-dir)
INC="-nostdinc -I../src -I../local -I/usr/include/freetype2 -I/usr/include/libpng16 -isystem $RD/include -isystem /usr/include/x86_64-linux-gnu -isystem /usr/include"
DEF='-DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 -DBUILD_GIT_HASH="5b0d5f6" -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103'
for u in metagen/metagen_main raddbg_server/raddbg_server_main radbin/radbin_main linker/lnk raddbg/raddbg_main; do
  printf "%s " $u; "$1" --bench-warm 1 ../src/$u.c /dev/null $DEF $INC 2>&1 | grep -o "mops=[0-9]* .text=[0-9]*" || echo FAIL
done
