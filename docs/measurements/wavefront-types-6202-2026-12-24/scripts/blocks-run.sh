#!/bin/bash
# run.sh BIN CORPUS: exact block counts of one corpus, as BIN.CORPUS.profdata
S=/tmp/claude-0/s/828884553907/scratchpad; I=/home/user/wf-inputs; C=$I/corpus; b=$1; u=$2; d=$S/pgo/$b.d; rm -rf $d; mkdir -p /dev/shm/pg-$b-$u; cd /dev/shm/pg-$b-$u
mapfile -t lua < <(ls $I/lua/src/*.c | grep -v /luac.c); mapfile -t musl < <( { ls $C/libc/musl/src/*/x86_64/*.c; ls $C/libc/musl/src/*/*.c; } | awk -F/ '!s[$NF]++'); mapfile -t ct < <(ls $I/c-testsuite/tests/single-exec/*.c)
R="-c -w -mcx16 -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 -DBUILD_GIT_HASH=\"5b0d5f6\" -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103 -nostdinc -I../src -I../local $(pkg-config --cflags freetype2) -isystem /usr/lib/clang/23/include -isystem /usr/include/x86_64-linux-gnu -isystem /usr/include"
export LLVM_PROFILE_FILE=$S/pgo/$b.$u.profraw; rm -f $LLVM_PROFILE_FILE
case $u in
 raddbg|radbin) (cd $I/raddebugger/build; $S/pgo/$b $R ../src/$u/${u}_main.c -o /dev/shm/pg-$b-$u/x.o);;
 lnk) (cd $I/raddebugger/build; $S/pgo/$b $R ../src/linker/lnk.c -o /dev/shm/pg-$b-$u/x.o);;
 sqlite3) $S/pgo/$b -w -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION -I$C/sqlite $C/sqlite/sqlite3.c -o x.o;;
 lua33) $S/pgo/$b -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c "${lua[@]}";;
 ctest) $S/pgo/$b -w -c "${ct[@]}";;
 musl) $S/pgo/$b -w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 -I$C/libc/musl/arch/x86_64 -I$C/libc/musl/arch/generic -I$C/musl-generated/obj/src/internal -I$C/libc/musl/src/include -I$C/libc/musl/src/internal -I$C/musl-generated/obj/include -I$C/libc/musl/include -c "${musl[@]}";;
esac
f=$LLVM_PROFILE_FILE; /usr/lib/llvm-23/bin/llvm-profdata merge -o $S/pgo/$b.$u.profdata $f || echo "no profile: $b $u"
