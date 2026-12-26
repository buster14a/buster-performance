#!/bin/bash
set -euo pipefail
export BUSTER_SWEEP_CORPORA=sqlite3,shell,lua33,musl1336,ctest220,raddbg,radbin,lnk
export BUSTER_SWEEP_BASE=7b7c81d0a91fcd162c4428dadeed119c34592afe
build/wf_bench --sweep build "$PWD/build/sweep-cc" "$PWD/build/wf-inputs" 8039b239980a572f4e408f1ac7a9e529c2f0af4f >build/dot-sweep-cc-build.log 2>&1
BUSTER_SWEEP_DRIVER=buster-wf-opt build/wf_bench --sweep build "$PWD/build/sweep-opt" "$PWD/build/wf-inputs" 8039b239980a572f4e408f1ac7a9e529c2f0af4f >build/dot-sweep-opt-build.log 2>&1
