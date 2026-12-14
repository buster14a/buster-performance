#!/usr/bin/env bash
# Step 1 again for head alone, after head.patch changed (base's compiler stands).
set -u
. $(dirname $0)/common.sh
git -C $W/head checkout -q -- . && git -C $W/head apply $W/head.patch
echo "head $(git -C $W/head rev-parse HEAD) + head.patch $(sha256sum $W/head.patch | cut -d' ' -f1)" >> $W/revisions.txt
$L timeout -k 5 1500 bash -c "cd $W/head && BUSTER_HOST_ARCH=znver5 ./build.sh --config Release > $W/build-head.log 2>&1"
log "head compiler exit $? sha256 $(sha256sum $W/head/build/compiler | cut -d' ' -f1)"
test -x $W/head/build/compiler
