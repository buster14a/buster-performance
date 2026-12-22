#!/bin/bash
# low.sh NAME [EXTRA llc-side clang flags]: MLIR source to an object, timed by stage
B=/usr/lib/llvm-23/bin; n=$1; shift
$B/mlir-opt $n.mlir --transform-interpreter --test-transform-dialect-erase-schedule 2> $n.err1 -o $n.1.mlir || $B/mlir-opt $n.mlir --transform-interpreter -o $n.1.mlir || exit 1
$B/mlir-opt $n.1.mlir --canonicalize --cse --convert-linalg-to-loops --convert-vector-to-scf --lower-affine --convert-scf-to-cf --expand-strided-metadata --lower-affine --convert-vector-to-llvm='enable-x86=1' --convert-math-to-llvm --convert-arith-to-llvm --convert-index-to-llvm --finalize-memref-to-llvm --convert-func-to-llvm='use-bare-ptr-memref-call-conv=1' --convert-cf-to-llvm --convert-ub-to-llvm --reconcile-unrealized-casts -o $n.2.mlir || exit 2
$B/mlir-translate --mlir-to-llvmir $n.2.mlir -o $n.ll || exit 3
clang -O3 -march=znver5 -Wno-everything "$@" -c $n.ll -o $n.o && nm $n.o | grep " T "
