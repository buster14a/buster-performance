#!/usr/bin/env bash
# surface.sh OUT: how many builtins, attributes, intrinsics, flags, predefined macros and linker options the installed clang, GNU ld and lld list about
# themselves. OUT/*.txt get the names; the counts go to the output. The names of builtins and attributes are strings of clang's library that
# __has_builtin and __has_attribute accept for x86-64.
set -eu
out=$1
mkdir -p "$out"
library=$(ls /usr/lib/llvm-23/lib/libclang-cpp.so* | head -1)
ask() { sed "s/.*/#if $1(&)\nYES &\n#endif/" | clang "${@:2}" -E -P -xc - 2> /dev/null | sed -n 's/^YES //p' | sort -u; }
strings -a "$library" | grep -E '^__(builtin|sync|atomic|c11_atomic|scoped_atomic)_[A-Za-z0-9_]+$' | sort -u | ask __has_builtin -march=znver5 > "$out/builtins.txt"
strings -a "$library" | grep -E '^[a-z][a-z0-9_]{2,40}$' | sort -u | ask __has_attribute > "$out/attributes.txt"
echo '#include <immintrin.h>' | clang -xc - -march=znver5 -fsyntax-only -Xclang -ast-list 2> /dev/null | grep -E '^_' | sort -u > "$out/intrinsic-functions.txt"
echo '#include <immintrin.h>' | clang -xc - -march=znver5 -E -dM 2> /dev/null | sed -nE 's/^#define (_(mm|xgetbv|rd|t)[a-z0-9_]*)\(.*/\1/p' | sort -u > "$out/intrinsic-macros.txt"
clang --autocomplete=- 2> /dev/null | cut -f1 | grep '^-' | sort -u > "$out/flags.txt"
clang -std=c17 -dM -E -xc /dev/null | awk '{ sub(/\(.*/, "", $2); print $2 }' | sort -u > "$out/macros-c17.txt"
clang -std=c23 -dM -E -xc /dev/null | awk '{ sub(/\(.*/, "", $2); print $2 }' | sort -u > "$out/macros-c23.txt"
ld.lld --help | grep -oE '^ +-[^ =,<]+' | tr -d ' ' | sort -u > "$out/lld-options.txt"
ld --help | grep -oE '^ +--?[^ =,<[-][^ =,<[]*' | tr -d ' ' | sort -u > "$out/gnu-ld-options.txt"
clang --version | head -1
wc -l "$out"/*.txt | sed 's|/.*/||'
