#!/bin/bash
# radunits.sh RAD OUT NAME=COMPILER...: each of the RAD Debugger's five Linux units compiled by each COMPILER's
# -c --tape -w with build.sh's debug options less -g and the -W options (the record's build-rad.sh line), from
# RAD/build; a line a unit and compiler: the exit status, which path wrote the object (.comment), the time, the
# object's size, and the tape path's reason where it left the unit.
R=$(cd "$1" && pwd); O=$(cd "$2" && pwd); shift 2
cd "$R/build" || exit 1
F=(-O0 -DBUILD_DEBUG=1 -mcx16 -I../src/ -I../local/ -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 $(pkg-config --cflags freetype2))
GIT=(-DBUILD_GIT_HASH=\"$(git -C "$R" describe --always --dirty)\" -DBUILD_GIT_HASH_FULL=$(git -C "$R" rev-parse HEAD))
for u in radbin/radbin_main:radbin raddbg_server/raddbg_server_main:raddbg_server linker/lnk:radlink metagen/metagen_main:metagen raddbg/raddbg_main:raddbg; do
  src=${u%%:*}; out=${u##*:}
  for pair in "$@"; do
    w=${pair%%=*}; B=${pair#*=}
    : > "$O/$out.$w.bails"
    s=$(date +%s.%N)
    BUSTER_TEST_TAPE_BAILS="$O/$out.$w.bails" timeout 300 "$B" -c --tape -w "${GIT[@]}" "${F[@]}" ../src/$src.c -o "$O/$out.$w.o" 2> "$O/$out.$w.err"; rc=$?
    e=$(date +%s.%N)
    kind=$(readelf -p .comment "$O/$out.$w.o" 2>/dev/null | grep -o 'buster[a-z -]*' | head -1)
    echo "$out ($w): exit $rc, object by '$kind', $(echo "$e - $s" | bc | cut -c1-5) s, $(stat -c %s "$O/$out.$w.o" 2>/dev/null) bytes; left for: $(cut -f1 "$O/$out.$w.bails" | head -1); $(head -1 "$O/$out.$w.err" | cut -c1-150)"
  done
done
