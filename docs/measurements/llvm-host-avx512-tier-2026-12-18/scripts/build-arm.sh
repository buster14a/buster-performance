#!/bin/bash
# build-arm.sh ARM ISA [CMAKE_ARGS...]: clang+lld 23.1.8, Release -O3, no LTO, -mtune=generic.
# Extra CMake arguments select PGO: -DLLVM_BUILD_INSTRUMENTED=IR, or -DLLVM_PROFDATA_FILE=FILE.
set -u
ARM=$1; ISA=$2; shift 2
WORK=${WORK:?set WORK to the work directory}
SRC=${SRC:-$WORK/llvm/llvm}
B=$WORK/build-$ARM
FLAGS="-march=$ISA -mtune=generic -gline-tables-only"
cmake -G Ninja -S $SRC -B $B \
  -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_C_COMPILER=/usr/bin/clang-23 -DCMAKE_CXX_COMPILER=/usr/bin/clang++-23 \
  -DLLVM_ENABLE_PROJECTS="clang;lld" -DLLVM_TARGETS_TO_BUILD=X86 \
  -DLLVM_ENABLE_LLD=ON -DLLVM_STATIC_LINK_CXX_STDLIB=ON \
  -DLLVM_ENABLE_ASSERTIONS=OFF \
  -DLLVM_ENABLE_ZLIB=OFF -DLLVM_ENABLE_ZSTD=OFF -DLLVM_ENABLE_LIBXML2=OFF \
  -DLLVM_ENABLE_LIBEDIT=OFF -DLLVM_ENABLE_LIBPFM=OFF -DLLVM_ENABLE_FFI=OFF \
  -DLLVM_ENABLE_CURL=OFF -DLLVM_ENABLE_HTTPLIB=OFF \
  -DLLVM_INCLUDE_TESTS=OFF -DLLVM_INCLUDE_BENCHMARKS=OFF -DLLVM_INCLUDE_EXAMPLES=OFF \
  -DCLANG_ENABLE_STATIC_ANALYZER=OFF -DCLANG_ENABLE_OBJC_REWRITER=OFF \
  -DLLVM_PARALLEL_LINK_JOBS=2 \
  "-DCMAKE_C_FLAGS=$FLAGS" "-DCMAKE_CXX_FLAGS=$FLAGS" \
  "-DCMAKE_EXE_LINKER_FLAGS=-static-libgcc" "$@" > $B.cmake.log 2>&1
rc=$?
if [ $rc -eq 0 ]; then
  nice -n 5 ninja -C $B clang lld > $B.ninja.log 2>&1
  rc=$?
fi
echo "build exit $rc" >> $B.ninja.log
