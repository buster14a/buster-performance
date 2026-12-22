#!/bin/bash
# One hold: generates and compiles the ten inputs of #4610's record from their generators (linker-comparison-2026-12-06).
# usage: prep.sh STEP
set -e
D=$HOME/buster-fast-bench/5843-claude; I=$D/inputs; mkdir -p $I; cd $I
case $1 in
small)
  mkdir -p hello sqlite_o sqlite_g
  printf '#include <stdio.h>\nint main(void) { puts("hello"); return 0; }\n' > hello/hello.c; clang -O2 -c hello/hello.c -o hello/hello.o
  for v in o g; do f=-O2; [ $v = g ] && f="-O2 -g"; for u in shell sqlite3; do clang $f -c sqlite/$u.c -o sqlite_$v/$u.o & done; done; wait
  R=$I/raddebugger; mkdir -p $R/build $R/local; cd $R/build
  flags="-fdiagnostics-absolute-paths -Wno-everything -msse2 -mcx16 -I../src/ -I../local/ -D_GNU_SOURCE -g -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf"
  for k in sse2 sse41 avx2 avx512; do clang -c -g -o blake3_${k}_x86-64_unix.o ../src/third_party/blake3/blake3_${k}_x86-64_unix.S; done
  rm -f blake3.a; ar rs blake3.a blake3_*_unix.o
  clang $flags -g -O0 -DBUILD_DEBUG=1 -DLNX_WM_ICON=1 '-DBUILD_GIT_HASH="5b0d5f6"' -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103 $(pkg-config --cflags freetype2 x11 xext xfixes xrandr gl egl) -c ../src/raddbg/raddbg_main.c -o raddbg.o ;;
synth_o|synth_g)
  [ -d synth ] || python3 $D/gen/synth.py 512 200 synth
  f=-O2; [ $1 = synth_g ] && f="-O2 -g"; mkdir -p $1; cd synth; ls *.c | sed 's/\.c$//' | xargs -P 14 -I{} clang $f -c {}.c -o ../$1/{}.o ;;
synthcpp_o|synthcpp_g)
  [ -d synthcpp ] || python3 $D/gen/synth_cpp.py 128 40 64 synthcpp
  f=-O2; [ $1 = synthcpp_g ] && f="-O2 -g"; mkdir -p $1; cd synthcpp; for s in *.cc *.cpp *.c; do [ -e $s ] && echo $s; done | xargs -P 14 -I{} sh -c 'clang++ -std=c++20 '"$f"' -c {} -o ../'$1'/$(echo {} | sed "s/\..*//").o' ;;
esac
echo finished $1
