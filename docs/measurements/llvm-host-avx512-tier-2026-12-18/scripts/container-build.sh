#!/bin/bash
# container-build.sh WORK: everything the cloud container did, in order (Ubuntu 24.04, 4 CPUs,
# apt clang 23.1.8 ++20261215074230+8bd1f7f0e771 as /usr/bin/clang-23, CMake 3.28.3, Ninja).
set -eu
W=$1
S=$(cd $(dirname $0) && pwd)
export WORK=$W
mkdir -p $W/in && cd $W
git clone -q --depth 1 --branch llvmorg-23.1.8 --filter=blob:none --no-checkout https://github.com/llvm/llvm-project.git llvm
git -C llvm sparse-checkout set --no-cone '/llvm/' '/clang/' '/lld/' '/cmake/' '/third-party/' '/libunwind/include/' '/libc/' '/runtimes/'
git -C llvm checkout -q
test "$(git -C llvm rev-parse HEAD)" = 8bd1f7f0e77138b8a5a310dd1d74e74510aa32a3
$S/build-arm.sh v3 x86-64-v3
$S/build-arm.sh v4 x86-64-v4
bash $S/relink-shuffled.sh $W/build-v4 $W/v4s 1
# LLD workload: the v3 arm's own clang link, captured with --reproduce (inputs only; every arm links them).
cd $W/build-v3
cmd=$(ninja -t commands bin/clang-23 | tail -1); cmd=${cmd#: && }; cmd=${cmd%% && *}
cmd=${cmd/-o bin\/clang-23 /-o $W\/repro-clang.out }
eval "$cmd -Wl,--reproduce=$W/in/clang-link.tar"
cd $W/in
curl -sS -O https://www.sqlite.org/2026/sqlite-amalgamation-3550000.zip
echo "c3408626159420e3096ff78825648787eb92e3e1250ecbae1ea096cfeb1fd782  sqlite-amalgamation-3550000.zip" | sha256sum -c
unzip -q -o sqlite-amalgamation-3550000.zip
cd $W
for t in rusage_run kt_summary kt_ibs_share kt_avx512_census; do
    clang-23 -O2 -march=x86-64 -Wall -Wextra -static -o $t $S/$t.c
done
objdump -d --no-show-raw-insn build-v3/bin/clang-23 | ./kt_avx512_census > v3-avx512-addresses-clang.txt 2> v3-census-clang.txt
for b in clang-23 lld; do
    objdump -d --no-show-raw-insn build-v4/bin/$b | ./kt_avx512_census > v4-avx512-addresses-${b%-23}.txt 2> v4-census-${b%-23}.txt
done
bash $S/stage.sh $W $W/stage
