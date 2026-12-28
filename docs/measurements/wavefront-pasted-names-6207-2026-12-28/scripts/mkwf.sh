#!/bin/bash
tree=$1; out=$2; shift 2; cd "$tree" || exit 1
mapfile -d '' -t zen5 < <(BUSTER_HOST_ARCH=znver5 ./build.sh print-host-flags)
clang "${zen5[@]}" $(sed -n 's/^buster-wf compile //p' src/buster/app/drivers.flags) -Isrc "$@" src/tests/compiler/driver.c -o "$out" $(sed -n 's/^buster-wf link //p' src/buster/app/drivers.flags)
