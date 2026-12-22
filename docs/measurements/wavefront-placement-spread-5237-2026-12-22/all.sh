#!/usr/bin/env bash
W=$HOME/buster-fast-bench/5237-claude; cd $W
./lock.sh timeout -k 5 118 ./build.sh $W/tree $W/bin > build.log 2>&1; rc=$?; echo "build exit $rc" >> build.log
[ $rc -eq 0 ] && (cd bin && sha256sum cc-p* wf_bench) > binaries.sha256 && ./sweep.sh $W/out > sweep.log 2>&1
