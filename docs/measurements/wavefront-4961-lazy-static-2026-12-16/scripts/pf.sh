#!/bin/bash
# usage: pf.sh NAME lstrlib|many|empty|sq -> page faults by faulting function and by 2 MB region
set -uo pipefail
D=~/buster-fast-bench/4961-session
NAME="$1"; W="${2:-lstrlib}"
T=/dev/shm/wfs_pf; mkdir -p $T
C=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
printf 'int x;\n' > $T/empty.c
printf '#include <stdio.h>\n#include <stdlib.h>\n#include <string.h>\n#include <math.h>\n#include <ctype.h>\n#include <limits.h>\n#include <locale.h>\n#include <float.h>\n#include <stddef.h>\nint x;\n' > $T/many.c
case $W in
  lstrlib) cd $D/corpora/lua-src; CMD="$D/bin/$NAME-cc-p0 -c -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX lstrlib.c -o $T/o.o" ;;
  many) cd $T; CMD="$D/bin/$NAME-cc-p0 -c -w many.c -o $T/o.o" ;;
  empty) cd $T; CMD="$D/bin/$NAME-cc-p0 -c -w empty.c -o $T/o.o" ;;
  sq) cd $C/sqlite; CMD="$D/bin/$NAME-cc-p0 -c -w -I. sqlite3.c -o $T/o.o" ;;
  rad|radbin|lnk)
    case $W in rad) U=raddbg/raddbg_main ;; radbin) U=radbin/radbin_main ;; lnk) U=linker/lnk ;; esac
    cd $D/corpora/rad/raddebugger/build
    CMD="$D/bin/$NAME-cc-p0 -c -w -O0 -mcx16 -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 -DBUILD_GIT_HASH=\"5b0d5f6\" -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103 -nostdinc -I../src -I../local -I../../headers/gui/freetype2 -I../../headers/gui/libpng16 -isystem ../../headers/gui -isystem ../../headers/clang -isystem ../../headers/system ../src/$U.c -o $T/o.o" ;;
esac
perf record -q -e page-faults -c 1 -d -o $T/perf.data $CMD > /dev/null 2>&1
perf script -i $T/perf.data -F ip,sym,addr 2>/dev/null > $T/script.txt
echo "total faults: $(wc -l < $T/script.txt)"
echo "-- by function"
awk '{print $NF}' $T/script.txt | sort | uniq -c | sort -rn | head -${TOP:-30}
echo "-- by 2MB region (addr>>21): count"
awk '{a=strtonum("0x"$1); printf "%x\n", int(a/2097152)}' $T/script.txt | sort | uniq -c | sort -rn | head -40
rm -rf $T
