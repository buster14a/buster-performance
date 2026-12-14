#!/bin/bash
# Compiles the RAD Debugger's raddbg unity unit as its build.sh's debug build does (-O0 -g, clang), and BLAKE3's
# assembly into blake3.a, as link inputs. Run inside a hold.
set -e
R=$HOME/buster-fast-bench/linkers-claude/inputs/raddebugger
mkdir -p $R/build $R/local
cd $R/build
flags="-fdiagnostics-absolute-paths -Wno-for-loop-analysis -Wno-incompatible-pointer-types-discards-qualifiers -Wno-initializer-overrides -Wno-compare-distinct-pointer-types -Wno-single-bit-bitfield-constant-conversion -Wno-deprecated-declarations -Wno-writable-strings -Wno-unknown-warning-option -Wno-deprecated-register -Wno-unused-local-typedef -msse2 -mcx16 -I../src/ -I../local/ -D_GNU_SOURCE -g -Wall -Wno-missing-braces -Wno-unused-function -Wno-unused-variable -Wno-unused-but-set-variable -Wno-unused-value -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf"
for k in sse2 sse41 avx2 avx512; do clang -c -g -o blake3_${k}_x86-64_unix.o ../src/third_party/blake3/blake3_${k}_x86-64_unix.S; done
rm -f blake3.a
ar rs blake3.a blake3_*_unix.o
time clang $flags -g -O0 -DBUILD_DEBUG=1 -DLNX_WM_ICON=1 $(pkg-config --cflags freetype2 x11 xext xfixes xrandr gl egl) -c ../src/raddbg/raddbg_main.c -o raddbg.o
ls -la raddbg.o blake3.a
