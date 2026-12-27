#!/bin/bash
# From the record: X0=... CXX=clang++-23 CC=clang-23 LLVM_INCLUDE=... bash inputs.sh OUT
set -euo pipefail
out=$(realpath -m "$1")
base=$(realpath ../cxx-rust-x0-6135-2026-12-23)
: "${X0:?set X0 to the corpus}" "${CXX:=clang++-23}" "${CC:=clang-23}" "${LLVM_INCLUDE:=/usr/lib/llvm-23/include}"
source "$base/corpus/flags.sh"
mkdir -p "$out/x0"
"$CXX" --version
"$CXX" -std=c++17 -I"$LLVM_INCLUDE" -fPIC -shared -O0 -g0 extract.cpp -o "$out/extract.so"
"$CXX" -std=c++17 -I"$LLVM_INCLUDE" -fPIC -shared -O0 -g0 "$base/budget/calls.cpp" -o "$out/calls.so"
"$CC" -std=gnu17 -O2 -Wall -Wextra -Werror resolve.c -o "$out/resolve"
"$CC" -std=c17 -O2 -Wall -Wextra -Werror audit.c -o "$out/audit"
OVERLOAD="$out/fixtures" "$CXX" -std=c++20 -Wall -Wextra -Werror -fsyntax-only -fplugin="$out/extract.so" fixtures.cpp
units=(containers regex ranges llvm json)
cmp "$base/corpus/units.tsv" "$X0/units.tsv"
for unit in "${units[@]}"; do
    cmp "$base/corpus/units/$unit.cpp" "$(x0_src "$unit")"
    read -ra flags <<<"$(x0_flags "$unit")"
    # Keep __FILE__ array extents and hence type interning stable across paths.
    flags+=("-fmacro-prefix-map=$X0=/workspace/scratch/corpus")
    OVERLOAD="$out/$unit" "$CXX" "${flags[@]}" -fplugin="$out/extract.so" -fsyntax-only "$(x0_src "$unit")"
    X0_CALLS="$out/x0/$unit" "$CXX" "${flags[@]}" -fplugin="$out/calls.so" -fsyntax-only "$(x0_src "$unit")"
    cmp <(cut -f2 "$out/x0/$unit") <(cut -f2 "$out/$unit.trace")
done
cd "$out"
python3 "$base/budget/calls.py" x0/{containers,regex,ranges,llvm,json} > calls.tsv
cmp "$base/budget/calls.tsv" calls.tsv
sha256sum *.bin *.types *.ref > oracle.sha256
for unit in fixtures "${units[@]}"; do
    ./resolve check "$unit"
    ./audit "$unit.ref" "$unit.got"
done
sha256sum *.got *.mask *.multi *.deduction *.attempt *.detail > checked.sha256
