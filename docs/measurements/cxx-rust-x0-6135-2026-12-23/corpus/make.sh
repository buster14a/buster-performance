#!/bin/bash
# Makes the frozen corpus of buster#6135 at DIR: the headers of the packages in packages.txt and the sources below.
# usage: make.sh DIR      (Ubuntu 24.04 with libstdc++-13-dev, llvm-23-dev and clang-23 from apt.llvm.org)
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
dir=$1
llvm=8bd1f7f0e771   # the revision that `clang++ --version` prints for the installed packages
mkdir -p "$dir/inc" "$dir/clang" "$dir/units" "$dir/src/json/nlohmann" "$dir/src/fmt/fmt" "$dir/src/pugixml"
cp -a /usr/include/. "$dir/inc/"
cp -a /usr/include/llvm-c-23/llvm-c "$dir/inc/llvm-23/"   # the C headers have a directory of their own
cp -a /usr/lib/llvm-23/lib/clang/23/include/. "$dir/clang/"
cp "$here"/units/*.cpp "$dir/units/"
get() { mkdir -p "$(dirname "$dir/$2")"; curl -sSfL --retry 3 -o "$dir/$2" "$1"; }
raw=https://raw.githubusercontent.com
get $raw/nlohmann/json/v3.11.3/single_include/nlohmann/json.hpp src/json/nlohmann/json.hpp
for f in base.h format.h format-inl.h; do get $raw/fmtlib/fmt/11.0.2/include/fmt/$f src/fmt/fmt/$f; done
for f in pugiconfig.hpp pugixml.hpp pugixml.cpp; do get $raw/zeux/pugixml/v1.14/src/$f src/pugixml/$f; done
awk -F'\t' '$3 ~ /^src\/llvm\// { print $3 }' "$here/units.tsv" | while read -r f; do get "$raw/llvm/llvm-project/$llvm/llvm/${f#src/llvm/}" "$f"; done
for f in VerifierInternal.h LLVMContextImpl.h ConstantsContext.h AttributeImpl.h SymbolTableListTraitsImpl.h; do get "$raw/llvm/llvm-project/$llvm/llvm/lib/IR/$f" "src/llvm/lib/IR/$f"; done   # Verifier and Instructions include them
cp "$here/units.tsv" "$dir/units.tsv"
(cd "$dir" && find . -type f ! -name SHA256SUMS -print0 | sort -z | xargs -0 sha256sum > SHA256SUMS)
echo "files $(wc -l < "$dir/SHA256SUMS"), tree digest $(sha256sum < "$dir/SHA256SUMS" | cut -c1-16)"
