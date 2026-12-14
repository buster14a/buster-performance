#!/usr/bin/env bash
# Step 1: each compiler built by its own build.sh --config Release with BUSTER_HOST_ARCH=znver5, a hold of the lock each.
set -u
. $(dirname $0)/common.sh
for t in base head; do
    $L timeout -k 5 1500 bash -c "cd $W/$t && BUSTER_HOST_ARCH=znver5 ./build.sh --config Release > $W/build-$t.log 2>&1"
    log "$t compiler exit $? sha256 $(sha256sum $W/$t/build/compiler | cut -d' ' -f1)"
done
test -x $W/base/build/compiler && test -x $W/head/build/compiler
