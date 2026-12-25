#!/bin/bash
# corp.sh BIN OUT [FLAGS]: objects of all corpora with driver BIN into OUT
B=$1; O=$2; shift 2; F="$*"; I=/tmp/wf-inputs; C=$I/corpus; rm -rf $O; mkdir -p $O/{sqlite,lua,musl,ctest,rad,values}
[ -x "$B" ] || { echo "no driver $B"; exit 2; }
(cd $O/sqlite; $B $F -w -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION -I$C/sqlite $C/sqlite/sqlite3.c -o sqlite3.o; $B $F -w -c -I$C/sqlite $C/sqlite/shell.c -o shell.o)&
(cd $O/lua; $B $F -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c $(ls $I/lua/src/*.c | grep -v /luac.c))&
(cd $O/musl; M=$C/libc/musl; declare -A S; L=(); for f in $M/src/*/x86_64/*.c $M/src/*/*.c; do n=${f##*/}; [ -n "${S[$n]}" ] || { S[$n]=1; L+=($f); }; done
 $B $F -w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 -I$M/arch/x86_64 -I$M/arch/generic -I$C/musl-generated/obj/src/internal -I$M/src/include -I$M/src/internal -I$C/musl-generated/obj/include -I$M/include -c "${L[@]}")&
(cd $O/ctest; $B $F -w -c $I/c-testsuite/tests/single-exec/*.c)&
wait
R=$I/raddebugger; mkdir -p $R/build; cd $R/build
RF="-c -w -mcx16 -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 -DBUILD_GIT_HASH=\"5b0d5f6\" -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103 -nostdinc -I../src -I../local $(pkg-config --cflags freetype2) -isystem $(clang -print-resource-dir)/include -isystem /usr/include/x86_64-linux-gnu -isystem /usr/include"
$B $F $RF ../src/raddbg/raddbg_main.c -o $O/rad/raddbg.o & $B $F $RF ../src/radbin/radbin_main.c -o $O/rad/radbin.o & $B $F $RF ../src/linker/lnk.c -o $O/rad/lnk.o & wait
sed -i -E 's/[0-2][0-9]:[0-5][0-9]:[0-5][0-9]/00:00:00/g' $O/rad/lnk.o
cd ${TREE:-/home/user/base}; for f in tests/wavefront/values/*.c tests/wavefront/gen/*.c tests/wavefront/cond/*.c; do [ -f $f ] && echo $f; done | xargs -P4 -I{} sh -c 'n=$(echo {} | tr / _); '$B' '"$F"' -w -c {} -o '$O'/values/$n.o 2>'$O'/values/$n.err || echo "refused {}" >> '$O'/refused'
