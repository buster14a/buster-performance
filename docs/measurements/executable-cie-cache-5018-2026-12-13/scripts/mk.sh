#!/bin/bash
# mk.sh NAME [PATCH]: tree NAME at origin/main (ffbd9ca9) with PATCH applied, built Release under the lock, its compiler
# kept as bin/NAME, then linked again at four placements of executable_benchmark.c's code (./build.sh shifts), kept as
# bin/NAMEsSHIFT. A hold of the lock a build. Writes NAME.status.
set -uo pipefail
cd ~/buster-fast-bench/5018-claude || exit 1
name=$1
export EXCLUSIVE_OWNER=claude-5018 EXCLUSIVE_TITLE="buster#5018 CIE cache" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/5018
mkdir -p bin
(
    rm -rf $name && git clone -q --shared repo $name && git -C $name checkout -q ffbd9ca9 || exit 1
    [ $# -lt 2 ] || git -C $name apply "$PWD/$2" || exit 1
    (cd $name && ~/buster-fast-bench/exclusive.sh timeout -k 5 1500 ./build.sh --config Release) || exit 1
    cp $name/build/compiler bin/$name || exit 1
    (cd $name && ~/buster-fast-bench/exclusive.sh timeout -k 5 1200 ./build.sh shifts --config Release ../shifts-$name executable_benchmark.c 64 448 1024 2560) || exit 1
    for s in 64 448 1024 2560; do cp shifts-$name/compiler-$s bin/${name}s$s || exit 1; done
    sha256sum bin/$name bin/${name}s* > $name.sha256
) > mk-$name.log 2>&1
status=$?
[ $status -eq 0 ] && echo ok > $name.status || echo "failure $status" > $name.status
