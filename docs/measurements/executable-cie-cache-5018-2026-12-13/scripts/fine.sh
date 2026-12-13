#!/bin/bash
# fine.sh NAME...: each tree NAME linked again at 16, 32 and 48 bytes of padding before executable_benchmark.c's code
# (./build.sh shifts), placements within a 64-byte line, kept as bin/NAMEsSHIFT.
cd ~/buster-fast-bench/5018-claude || exit 1
export EXCLUSIVE_OWNER=claude-5018 EXCLUSIVE_TITLE="buster#5018 CIE cache" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/5018
for name in "$@"; do
    (cd $name && ~/buster-fast-bench/exclusive.sh timeout -k 5 1200 ./build.sh shifts --config Release ../fine-$name executable_benchmark.c 16 32 48) > fine-$name.log 2>&1 || { echo "fine $name failed" >> fine.status; continue; }
    for s in 16 32 48; do cp fine-$name/compiler-$s bin/${name}s$s; done
    sha256sum bin/${name}s16 bin/${name}s32 bin/${name}s48 >> fine.sha256
done
echo done >> fine.status
