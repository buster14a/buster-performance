#!/bin/sh
# Byte-identity of buster-wf-cc objects, base 972214c8 vs #5325, over SQLite, Lua and musl.
B=~/buster-fast-bench/5325-claude
O=/dev/shm/5325-claude-ident
C=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
L=~/buster-fast-bench/4961-fable52/corpora/lua-src
rm -rf $O && mkdir -p $O/base $O/cand
for v in base cand; do
  d=$B; [ $v = base ] && d=$B-base
  ~/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang -O3 -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror -static -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info -Wl,-e,wf_cc_start -I$d/src $d/tools/wavefront/wf_cc.c -o $O/cc-$v || exit 1
done
MUSL="-w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 -I$C/libc/musl/arch/x86_64 -I$C/libc/musl/arch/generic -I$C/musl-generated/obj/src/internal -I$C/libc/musl/src/include -I$C/libc/musl/src/internal -I$C/musl-generated/obj/include -I$C/libc/musl/include"
n=0; same=0; diff=0; failb=0; failc=0
run() { # tag src flags...
  tag=$1; src=$2; shift 2
  n=$((n+1))
  $O/cc-base -c "$src" -o $O/base/$tag.o "$@" 2>>$O/base.err; rb=$?
  $O/cc-cand -c "$src" -o $O/cand/$tag.o "$@" 2>>$O/cand.err; rc=$?
  [ $rb -ne 0 ] && failb=$((failb+1))
  [ $rc -ne 0 ] && failc=$((failc+1))
  if [ $rb -eq 0 ] && [ $rc -eq 0 ] && cmp -s $O/base/$tag.o $O/cand/$tag.o; then same=$((same+1)); else diff=$((diff+1)); echo "DIFF $tag ($src) base=$rb cand=$rc"; fi
}
run sqlite3 $C/sqlite/sqlite3.c -I$C/sqlite
run shell $C/sqlite/shell.c -I$C/sqlite
for f in $L/*.c; do run lua_$(basename $f .c) $f; done
i=0
for f in $C/libc/musl/src/*/*.c $C/libc/musl/src/*/x86_64/*.c; do i=$((i+1)); run musl_$i $f $MUSL; done
echo "units $n, identical $same, different $diff, base failures $failb, cand failures $failc"
grep -c "file not found" $O/cand.err 2>/dev/null | sed 's/^/cand "file not found" lines: /'
