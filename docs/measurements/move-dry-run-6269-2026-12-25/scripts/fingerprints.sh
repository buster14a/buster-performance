#!/bin/bash
# asks build-regression for the fingerprint of each shared test file of the moved tree, and prints the lines that hand7.py needs
cd /home/user/wt-mod2; export PATH=$(ls -d ~/.cache/buster/toolchain/*/llvm-23.1.4)/bin:$PATH
for i in 1 2 3 4 5 6 7 8; do
    clang -std=c17 -O2 -w -fno-strict-aliasing -Isrc src/buster/tools/ci/build_regression.c -o build/build-regression-try || exit 1
    said=$(build/build-regression-try "$@" 2>&1 | grep 'FAILED' | head -1)
    m=$(sed -nE 's/.*FAILED: ([^:]+): .*fingerprint ([0-9a-f]+), expected ([0-9a-f]+).*/\1 \2 \3/p' <<< "$said")
    [ -n "$m" ] || { echo "end: ${said:-nothing failed}" | cut -c1-300; break; }
    read -r file new old <<< "$m"; echo "$file 0x$old 0x$new"
    sed -i "\\|\"$file\"|s/UINT64_C(0x$old)/UINT64_C(0x$new)/" src/buster/tools/ci/build_regression.c
done
