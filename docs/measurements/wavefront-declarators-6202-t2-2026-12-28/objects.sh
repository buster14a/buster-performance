#!/bin/bash
# objs.sh DRIVER OUT [driver options]: objects of the corpora and the value fixtures
D=$1; O=$2; shift 2; X="$*"; I=/tmp/wf-inputs; M=$I/corpus/libc/musl; G=$I/corpus/musl-generated/obj
R=/home/user/buster/src/samples/compiler/values
rm -rf "$O"; mkdir -p $O/{sqlite,lua,musl,ctest,values,rad}
export D O X I M G R
one() { # kind file
  local n; n=$(echo "$2" | sed 's|^/||; s|/|_|g')
  case $1 in
  sqlite) $D $X -w -I$I/corpus/sqlite -c "$2" -o $O/sqlite/$n.o;;
  lua) $D $X -w -DLUA_USE_LINUX -c "$2" -o $O/lua/$n.o;;
  musl) $D $X -w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 -I$M/arch/x86_64 -I$M/arch/generic -I$G/src/internal -I$M/src/include -I$M/src/internal -I$G/include -I$M/include -c "$2" -o $O/musl/$n.o;;
  ctest) $D $X -w -c "$2" -o $O/ctest/$n.o;;
  values) $D $X -w -I$R -c "$2" -o $O/values/$n.o;;
  rad) cd $I/raddebugger/build 2>/dev/null || { mkdir -p $I/raddebugger/build; cd $I/raddebugger/build; }
     $D $X -w -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 '-DBUILD_GIT_HASH="5b0d5f6"' -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103 -I../src -I../local -I/usr/include/freetype2 -c ../src/$2.c -o $O/rad/$n.o;;
  esac 2>$O/$1/$n.err; echo $? > $O/$1/$n.rc; [ -s $O/$1/$n.err ] || rm -f $O/$1/$n.err; }
export -f one
{ for f in sqlite3.c shell.c; do echo sqlite $I/corpus/sqlite/$f; done
  for f in radbin/radbin_main linker/lnk raddbg/raddbg_main; do echo rad $f; done
  find $I/lua -name '*.c' | grep -v '/ltests\|luac.c' | sort | sed 's/^/lua /'
  find $I/c-testsuite -path '*single-exec*' -name '*.c' | sort | sed 's/^/ctest /'
  find $R -name '*.c' | sort | sed 's/^/values /'
  find $M/src -name '*.c' | sort | sed 's/^/musl /'
} | xargs -P4 -n 40 bash -c 'while [ $# -gt 1 ]; do one $1 $2; shift 2; done' _
( cd $O; find . -type f | sort | xargs sha256sum > $O.sum )
echo "$(find $O -name '*.o' | wc -l) objects, $(cat $(find $O -name '*.rc') | grep -vc '^0$') failures"
