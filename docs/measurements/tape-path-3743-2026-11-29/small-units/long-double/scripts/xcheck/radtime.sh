#!/bin/bash
# radtime.sh: the RAD Debugger's five Linux units (EpicGamesExt/raddebugger at 5b0d5f6, rad/raddebugger) compiled by
# this build's -c --tape -w (../tree-main) and by clang -O0, whole processes on CPU 2: build.sh's debug options less
# -g and the -W options (the tape record's build-rad.sh line). A unit's bytes are the files it enters, each once
# (clang's -M list). The library headers this machine has no packages for are copies in rad/sysinc. One hold.
W=$(cd "$(dirname "$0")" && pwd); R=$W/raddebugger; B=$W/../tree-main/build/compiler
clang=$(ls -d ~/.cache/buster/benchpress-clang/*/bin | head -1)/clang
cd "$R/build" || exit 1
(cd $W/../tree-main && git log --oneline -1 && git status --short | head -5)
F=(-O0 -DBUILD_DEBUG=1 -mcx16 -I../src/ -I../local/ -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 -I$W/sysinc/freetype2 -I$W/sysinc/libpng16 -isystem $W/sysinc '-DBUILD_GIT_HASH="5b0d5f6"' -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103)
E=task-clock,cycles:u,instructions:u,branch-misses:u,cycles:k,page-faults
for u in metagen/metagen_main raddbg_server/raddbg_server_main radbin/radbin_main linker/lnk raddbg/raddbg_main; do
  files=$($clang -M -w "${F[@]}" ../src/$u.c 2>/dev/null | tr ' \\' '\n\n' | grep -v ':$' | grep . | sort -u)
  bytes=$(for f in $files; do stat -c %s "$f"; done | awk '{ s += $1 } END { print s }')
  echo "== $u: $(echo "$files" | wc -l) files, $bytes bytes entered"
  for round in 1 2; do
    echo "-- tape, round $round"
    taskset -c 2 perf stat -r 10 -e $E "$B" -c --tape -w "${F[@]}" ../src/$u.c -o /dev/shm/3743-rad.o 2>&1 | grep -E "task-clock|cycles|instructions|branch-misses|page-faults|elapsed" | cut -c1-100
  done
  echo "   object: $(stat -c %s /dev/shm/3743-rad.o) bytes, by $(readelf -p .comment /dev/shm/3743-rad.o | grep -o 'buster[a-z ]*' | head -1)"
  echo "-- clang -O0"
  taskset -c 2 perf stat -r 3 -e task-clock,cycles:u,instructions:u "$clang" -c -w "${F[@]}" ../src/$u.c -o /dev/shm/3743-rad-clang.o 2>&1 | grep -E "task-clock|cycles|instructions|elapsed" | cut -c1-100
  echo "   object: $(stat -c %s /dev/shm/3743-rad-clang.o) bytes"
done
rm -f /dev/shm/3743-rad.o /dev/shm/3743-rad-clang.o
