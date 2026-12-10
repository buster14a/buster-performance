#!/bin/bash
# zen5-build.sh TREE: a Release compiler with the zen5 bundle's settings (tools/ci/zen5-bundle.sh), but this host's toolchain.
cd "$1" && BUSTER_HOST_ARCH=znver5 BUSTER_DEBUG_INFO=0 BUSTER_LINKER=lld BUSTER_BAKE=0 BUSTER_PGO=0 BUSTER_PGO_TRAIN='' BUSTER_PGO_CORPUS='' \
  BUSTER_CLANG_TIMING=off BUSTER_PARALLEL_CODEGEN=auto BUSTER_RELEASE_PARTS=0 ./build.sh --config Release
