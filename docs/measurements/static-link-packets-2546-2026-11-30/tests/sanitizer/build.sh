#!/usr/bin/env bash
set -euo pipefail
source /workspace/scratch/99a551fac3d0/toolchain/env.sh
repo=/workspace/scratch/99a551fac3d0/buster
out=/workspace/scratch/99a551fac3d0/sanitizer-2546
cd "$repo"
flags=(
    '-DCMAKE_INTDIR="Release"'
    -march=x86-64-v4 -maes -mgfni -mvaes -mavx512vbmi -mavx512vbmi2
    -mavx512vpopcntdq -mavx512bitalg -mavx512vnni
    "-I$repo/src" -fwrapv -funsigned-char -fno-strict-aliasing -Wall -Werror
    -fno-stack-protector -DBUSTER_HOST_SSP_DEFAULT=BUSTER_PREDEFINES_SSP_OFF
    '-DBUSTER_CLANG_DEFAULT_TARGET="x86_64-unknown-linux-gnu"'
    -DBUSTER_EXECUTABLE_UNIT -ffunction-sections "-fmacro-prefix-map=$repo/="
    -O1 -gdwarf-4 -gline-tables-only -fno-omit-frame-pointer
    -fsanitize=address,undefined,bounds -fsanitize-address-use-after-scope
    -fsanitize-address-use-after-return=always -fno-sanitize-recover=all
    -fno-sanitize-trap=all -fPIE
)
objects=()
set -x
clang "${flags[@]}" -Wno-unused-function -c "$out/link-harness.c" -o "$out/link-harness.o"
objects+=("$out/link-harness.o")
for unit in main_unit_link main_unit_executable main_unit_dynamic; do
    clang "${flags[@]}" -c "$repo/src/buster/compiler/$unit.c" -o "$out/$unit.o"
    objects+=("$out/$unit.o")
done
clang -fuse-ld=lld -pie -pthread -fsanitize=address,undefined,bounds -shared-libasan \
    -Wl,--gc-sections "-Wl,-rpath,/workspace/scratch/99a551fac3d0/toolchain/llvm/lib/clang/23/lib/x86_64-unknown-linux-gnu" \
    "${objects[@]}" -lm -o "$out/link-harness"
