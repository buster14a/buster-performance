#!/bin/bash
# Reconstitute just the five X0 units and their include roots on x86-64.
# Needs the system C++ build toolchain and Clang's shared library dependencies.
set -euo pipefail
out=$(realpath -m "$1")
base=$(realpath ../cxx-rust-x0-6135-2026-12-23)
here=$PWD
mkdir -p "$out/corpus/units" "$out/corpus/src/json/nlohmann"
cd "$out"
while read -r sha name; do
    case "$name" in
        libc6-dev*) url=https://snapshot.ubuntu.com/ubuntu/20261216T000000Z/pool/main/g/glibc/$name ;;
        linux-libc-dev*) url=https://snapshot.ubuntu.com/ubuntu/20261216T000000Z/pool/main/l/linux/$name ;;
        libstdc++*) url=https://archive.ubuntu.com/ubuntu/pool/main/g/gcc-13/$name ;;
        json.hpp) url=https://raw.githubusercontent.com/nlohmann/json/v3.11.3/single_include/nlohmann/json.hpp ;;
        *) url=https://apt.llvm.org/noble/pool/main/l/llvm-toolchain-23/$name ;;
    esac
    if [[ ! -f $name ]]; then
        curl -fsSL --retry 3 "$url" -o "$name"
    fi
    echo "$sha  $name" | sha256sum --check
    if [[ $name == *.deb ]]; then
        dpkg-deb --extract "$name" root
    fi
done < "$here/packages.sha256"
cp -a root/usr/include/llvm-c-23/llvm-c root/usr/include/llvm-23/
ln -sfn "$out/root/usr/include" corpus/inc
ln -sfn "$out/root/usr/lib/llvm-23/lib/clang/23/include" corpus/clang
cp "$base"/corpus/units/{containers,regex,ranges,llvm,json}.cpp corpus/units/
cp "$base/corpus/units.tsv" corpus/
cp json.hpp corpus/src/json/nlohmann/
cd corpus
sha256sum --check "$here/sources.sha256"
