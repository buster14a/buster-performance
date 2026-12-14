#!/usr/bin/env bash
set -euo pipefail
source /workspace/scratch/99a551fac3d0/toolchain/env.sh
cd -- "${1:?repository directory is required}"
mkdir -p build
if [[ "$PWD" != /workspace/scratch/99a551fac3d0/buster-base ]]; then
    cp /workspace/scratch/99a551fac3d0/buster-base/build/link-harness.c build/link-harness.c
fi
./build.sh --config Release --target buster_main_unit_link --target buster_main_unit_dynamic --target buster_main_unit_executable --target buster_snapshot_benchmark --target buster_bind_benchmark --target buster_link_benchmark --jobs 1
clang -O3 -march=x86-64-v4 -maes -mgfni -mvaes -mavx512vbmi -mavx512vbmi2 -mavx512vpopcntdq -mavx512bitalg -mavx512vnni -Isrc -fwrapv -funsigned-char -fno-strict-aliasing -Wall -Werror -Wno-unused-function -fno-stack-protector -DBUSTER_EXECUTABLE_UNIT -DBUSTER_HOST_STATIC=1 -ffunction-sections -c build/link-harness.c -o build/link-harness.o
objects=(build/link-harness.o)
for unit in main_unit_link main_unit_executable main_unit_dynamic snapshot_benchmark bind_benchmark link_benchmark; do
    objects+=("build/cmake/vector-g0/CMakeFiles/buster_${unit}.dir/Release/src/buster/compiler/${unit}.c.o")
done
clang -fuse-ld=lld -static -pthread -Wl,--gc-sections "${objects[@]}" -lm -o build/link-harness
printf '%s\n' "$PWD/build/link-harness"
