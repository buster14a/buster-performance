#!/bin/bash
# Release builds (znver5, no debug information, as the 9700X's nightly) of main's merges, in commit order.
set -u
w=/tmp/claude-0/s/747789512390/scratchpad/bisect-tree
out=/tmp/claude-0/s/747789512390/scratchpad/bisect-bin
# As tools/ci/zen5-bundle.sh builds the measured product.
export BUSTER_HOST_ARCH=znver5 BUSTER_DEBUG_INFO=0 BUSTER_LINKER=lld BUSTER_BAKE=0 BUSTER_PGO=0 BUSTER_RELEASE_PARTS=0 BUSTER_PARALLEL_CODEGEN=auto
unset SOURCE_DATE_EPOCH CPATH C_INCLUDE_PATH
cd "$w" || exit 1
for rev in "$@"; do
    git checkout -q --detach "$rev" || { echo "$rev checkout-failed"; continue; }
    start=$(date +%s)
    if ./build.sh --config Release > "$out/build-$rev.log" 2>&1; then
        cp build/compiler "$out/compiler-$rev"
        echo "$rev built $(( $(date +%s) - start ))s $(sha256sum build/compiler | cut -c1-16)"
    else
        echo "$rev build-failed $(( $(date +%s) - start ))s"
    fi
done
echo finished-builds
