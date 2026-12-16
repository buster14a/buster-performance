#!/bin/bash
# usage: kern.sh NAME [REPS] -> user/kernel cycles, faults for tiny units: empty, one include, lstrlib
set -uo pipefail
D=~/buster-fast-bench/4961-session
NAME="$1"; R="${2:-300}"
T=/dev/shm/wfs_k; mkdir -p $T
printf 'int x;\n' > $T/empty.c
printf '#include <stdio.h>\nint x;\n' > $T/stdio.c
printf '#include <stdio.h>\n#include <stdlib.h>\n#include <string.h>\n#include <math.h>\n#include <ctype.h>\n#include <limits.h>\n#include <locale.h>\n#include <float.h>\n#include <stddef.h>\nint x;\n' > $T/many.c
EV=cycles:u,cycles:k,page-faults,instructions:u,instructions:k
run() { # label, cwd, args
  local l="$1"; shift; local cwd="$1"; shift
  out=$(cd $cwd && taskset -c 2 perf stat -r $R -x, -e $EV "$@" 2>&1)
  echo "$l $(echo "$out" | awk -F, '{ if ($3 ~ /page-faults/) printf "%s=%.1f ", $3, $1; else printf "%s=%.3fM ", $3, $1/1e6 }')"
}
run empty $T $D/bin/$NAME-cc-p0 -c -w empty.c -o $T/o.o
run stdio $T $D/bin/$NAME-cc-p0 -c -w stdio.c -o $T/o.o
run many $T $D/bin/$NAME-cc-p0 -c -w many.c -o $T/o.o
run lstrlib $D/corpora/lua-src $D/bin/$NAME-cc-p0 -c -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX lstrlib.c -o $T/o.o
run true $T /bin/true
(cd $T && strace -c $D/bin/$NAME-cc-p0 -c -w many.c -o $T/o.o 2>&1 | awk '$4 ~ /^[0-9]+$/ {printf "%s:%s ", $NF, $4}'; echo)
(cd $T && strace -c $D/bin/$NAME-cc-p0 -c -w empty.c -o $T/o.o 2>&1 | awk '$4 ~ /^[0-9]+$/ {printf "%s:%s ", $NF, $4}'; echo)
rm -rf $T
