#!/bin/bash
# usage: gates.sh SRCNAME GATE -> run one wf_gates gate (build first) on src-SRCNAME with this session's corpora
set -uo pipefail
D=~/buster-fast-bench/4961-session
SRC=$D/src-$1; G="$2"
TMP=/dev/shm/wfs_gates_$1
CL=~/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang
mkdir -p $TMP
$CL -O2 -Wall -Wextra -Werror $SRC/tools/wavefront/wf_gates.c -o $TMP/wf_gates
CT=~/buster-fast-bench/wf-c-testsuite/tests/single-exec; [ -d "$CT" ] || CT=$D/corpora/ctest
LUA=~/buster-fast-bench/wf-m1/corpora/lua-5.4.8/src; [ -d "$LUA" ] || LUA=$D/corpora/lua-src
cd $SRC && $TMP/wf_gates --repo $SRC --only "$G" --tmp $TMP --keep-tmp --ctest "$CT" --lua "$LUA" --lua-scripts $D/corpora/lua --rad $D/corpora/rad --clang $CL 2>&1 | tail -${TAILN:-25}
