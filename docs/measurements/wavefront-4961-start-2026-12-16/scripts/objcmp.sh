#!/bin/bash
# usage: objcmp.sh BASE CAND -> compile every corpus with both cc drivers and compare objects byte for byte
set -uo pipefail
B=/home/user/work/bin/$1-cc; N=/home/user/work/bin/$2-cc
C=/home/user/corpora
T=/dev/shm/objcmp_$$; mkdir -p $T/a $T/b
fail=0; total=0
cmp1() { # name, cwd, args...
  local name="$1"; shift; local cwd="$1"; shift
  (cd "$cwd" && $B "$@" -o $T/a/$name.o) >/dev/null 2>$T/a/$name.err; local ra=$?
  (cd "$cwd" && $N "$@" -o $T/b/$name.o) >/dev/null 2>$T/b/$name.err; local rb=$?
  total=$((total+1))
  if [ $ra -ne $rb ] || ! cmp -s $T/a/$name.o $T/b/$name.o; then echo "DIFF: $name (rc $ra vs $rb)"; fail=$((fail+1)); fi
}
cmp1 sqlite3 $C -c -w -I$C/sqlite $C/sqlite/sqlite3.c
cmp1 shell $C -c -w -I$C/sqlite $C/sqlite/shell.c
RADF=(-c -w -O0 -mcx16 -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 '-DBUILD_GIT_HASH="5b0d5f6"' -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103 -nostdinc -I../src -I../local -I../../headers/gui/freetype2 -I../../headers/gui/libpng16 -isystem ../../headers/gui -isystem ../../headers/clang -isystem ../../headers/system)
for u in raddbg/raddbg_main radbin/radbin_main linker/lnk metagen/metagen_main raddbg_server/raddbg_server_main; do
  cmp1 rad_$(basename $u) $C/rad/raddebugger/build "${RADF[@]}" ../src/$u.c
done
cmp1 rad_assets $C/rad -c -w raddbg-assets.c
# sqlite with tile targets
for tt in 4096 24576; do cmp1 sqlite3_t$tt $C -c -w --tile-target $tt -I$C/sqlite $C/sqlite/sqlite3.c; done
# lua singles
for f in $C/lua-src/*.c; do cmp1 lua_$(basename $f .c) $C -c -w $f; done
# c-testsuite singles
for f in $C/ctest/*.c; do cmp1 ct_$(basename $f .c) $C -c -w $f; done
# musl singles (every 6th) and one batch dir compare
MF=(-w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 -I$C/libc/musl/arch/x86_64 -I$C/libc/musl/arch/generic -I$C/musl-generated/obj/src/internal -I$C/libc/musl/src/include -I$C/libc/musl/src/internal -I$C/musl-generated/obj/include -I$C/libc/musl/include)
i=0
while read -r f; do i=$((i+1)); if [ $((i % ${MUSL_STRIDE:-6})) -eq 0 ]; then cmp1 musl_$i $C -c "${MF[@]}" $f; fi; done < /home/user/work/musl_files.txt
# musl batch: all 1336 in one process each, compare directories
mkdir -p $T/ma $T/mb
(cd $T/ma && $B "${MF[@]}" -c $(cat /home/user/work/musl_files.txt | tr '\n' ' ')) >/dev/null 2>&1; ra=$?
(cd $T/mb && $N "${MF[@]}" -c $(cat /home/user/work/musl_files.txt | tr '\n' ' ')) >/dev/null 2>&1; rb=$?
total=$((total+1)); if [ $ra -ne $rb ] || ! diff -rq $T/ma $T/mb >/dev/null; then echo "DIFF: musl batch (rc $ra vs $rb)"; diff -rq $T/ma $T/mb | head -5; fail=$((fail+1)); fi
# lua batch
mkdir -p $T/la $T/lb
(cd $T/la && $B -w -c $(ls $C/lua-src/*.c | tr '\n' ' ')) >/dev/null 2>&1; ra=$?
(cd $T/lb && $N -w -c $(ls $C/lua-src/*.c | tr '\n' ' ')) >/dev/null 2>&1; rb=$?
total=$((total+1)); if [ $ra -ne $rb ] || ! diff -rq $T/la $T/lb >/dev/null; then echo "DIFF: lua batch (rc $ra vs $rb)"; fail=$((fail+1)); fi
# wavefront test fixtures compiled as units
for f in /home/user/buster/tests/wavefront/values/*.c /home/user/buster/tests/wavefront/preamble/*.c; do cmp1 fx_$(basename $(dirname $f))_$(basename $f .c) $(dirname $f) -c -w $f; done
echo "objcmp: $((total-fail))/$total identical"
rm -rf $T
[ $fail -eq 0 ]
