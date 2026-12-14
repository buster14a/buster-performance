#!/usr/bin/env bash
# usage: objcmp.sh BIN_A BIN_B : compares objects of sqlite3.c, shell.c and the Lua units
set -uo pipefail
C=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
L=$HOME/buster-fast-bench/wf-m1/corpora/lua-5.4.8/src
S=$(mktemp -d /dev/shm/wf4961cmp.XXXXXX); trap "rm -rf $S" EXIT
same=0; diff=0
for f in $C/sqlite/sqlite3.c $C/sqlite/shell.c $L/*.c; do
  b=$(basename $f .c)
  "$1" -c -w -I$C/sqlite -DLUA_COMPAT_5_3 -DLUA_USE_LINUX $f -o $S/$b.a.o 2>/dev/null
  "$2" -c -w -I$C/sqlite -DLUA_COMPAT_5_3 -DLUA_USE_LINUX $f -o $S/$b.b.o 2>/dev/null
  if cmp -s $S/$b.a.o $S/$b.b.o; then same=$((same+1)); else diff=$((diff+1)); echo "differs: $b"; fi
done
echo "same=$same differs=$diff"
