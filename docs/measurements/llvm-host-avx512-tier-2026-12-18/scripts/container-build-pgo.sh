#!/bin/bash
# container-build-pgo.sh WORK: the PGO matrix's container side. Run after container-build.sh in the same WORK
# (it reuses build-v3's ninja commands for training and its non-PGO v3 arm as a reference).
set -eu
W=$1
S=$(cd $(dirname $0) && pwd)
export WORK=$W
$S/build-arm.sh v3i x86-64-v3 -DLLVM_BUILD_INSTRUMENTED=IR
# Training corpus (shares no input with the benchmarks): 30 TUs (train-cmds.txt in run-pgo-2026-12-18/,
# regenerated from build-v3 with `ninja -t commands OBJ | tail -1`), Lua 5.4.7, LLD relinking lld.
cd $W/in
curl -sS -O https://www.lua.org/ftp/lua-5.4.7.tar.gz
echo "9fbf5e28ef86c69858f6d3d34eccc32e911c1a28b4120ff3e84aaa70cfbf1e30  lua-5.4.7.tar.gz" | sha256sum -c
tar -xzf lua-5.4.7.tar.gz
cd $W/build-v3
cmd=$(ninja -t commands bin/lld | tail -1); cmd=${cmd#: && }; cmd=${cmd%% && *}
cmd=${cmd/-o bin\/lld /-o \/dev\/shm\/repro-lld.out }
eval "$cmd -Wl,--reproduce=$W/in/lld-link.tar"; rm -f /dev/shm/repro-lld.out
cd $W/in && rm -rf lld-train && tar -xf lld-link.tar && mv lld-link lld-train
bash $S/train.sh $W
$S/build-arm.sh v3p x86-64-v3 -DLLVM_PROFDATA_FILE=$W/llvm.profdata
$S/build-arm.sh v4p x86-64-v4 -DLLVM_PROFDATA_FILE=$W/llvm.profdata
bash $S/relink-shuffled.sh $W/build-v4p $W/v4ps 1
cd $W
for b in clang-23 lld; do
    objdump -d --no-show-raw-insn build-v4p/bin/$b | ./kt_avx512_census > v4p-avx512-addresses-${b%-23}.txt 2> v4p-census-${b%-23}.txt
done
bash $S/stage.sh $W $W/stage v3p=build-v3p/bin v4p=build-v4p/bin v4ps=v4ps v3=build-v3/bin
# On benchpress: ARMS="v3p v4p v4ps v3" IBS_ARM=v4p ~/llvm-host-isa-kt/scripts/run-9700x.sh
