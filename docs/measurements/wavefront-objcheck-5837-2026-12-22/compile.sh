S=${S:?a directory with gv2/ (wf_gates --keep-tmp)}; I=${I:?fetch-wavefront.sh's directory}; R=${R:?the buster checkout}; O=${O:?output}
kind=$1
case $kind in wf) CC="$S/gv2/buster-wf-cc";; opt) CC="$S/gv2/buster-wf-opt --wf-opt -O2";; c0) CC="clang -O0 -fno-pic -fasynchronous-unwind-tables ";; c2) CC="clang -O2 -fno-pic -fasynchronous-unwind-tables";; g2) CC="gcc -O2 -fno-pic -fasynchronous-unwind-tables";; esac
mkdir -p $kind/lua $kind/ctest $kind/musl $kind/values $kind/big
M=$I/corpus/libc/musl; G=$I/corpus/musl-generated/obj
one() { $CC -w "$@" 2>/dev/null || echo "$2" >> $O/$kind/refused; }
for f in $I/lua/src/*.c; do one -c $f -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -o $O/$kind/lua/$(basename $f .c).o; done
for f in $I/c-testsuite/tests/single-exec/*.c; do one -c $f -o $O/$kind/ctest/$(basename $f .c).o; done
for f in $R/tests/wavefront/values/*.c; do one -c $f -I$R/tests/wavefront/values -o $O/$kind/values/$(basename $f .c).o; done
one -c $I/corpus/sqlite/sqlite3.c -DSQLITE_THREADSAFE=0 -o $O/$kind/big/sqlite3.o
one -c $I/corpus/sqlite/shell.c -I$I/corpus/sqlite -o $O/$kind/big/shell.o
find $M/src -name '*.c' | sort > $O/musl.lst
while read f; do one -c $f -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 -I$M/arch/x86_64 -I$M/arch/generic -I$G/src/internal -I$M/src/include -I$M/src/internal -I$G/include -I$M/include -o $O/$kind/musl/$(echo ${f#$M/src/} | tr / _ | sed 's/c$/o/'); done < $O/musl.lst
