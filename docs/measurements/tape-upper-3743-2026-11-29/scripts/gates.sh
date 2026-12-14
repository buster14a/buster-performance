#!/bin/bash
# gates.sh TREE: TREE (a worktree) built for Release; the repository's checks that read the tape path's sources;
# test-tape; cases/r154.c through the product's own -c --tape; test-tape alone for CI's vector target and under
# ASan+UBSan, MSan and TSan; the static analyzer's command over c_tape.c. Run under the lock.
W=$(cd "$(dirname "$0")" && pwd)
tree=$1
cd "$W/$tree" || exit 1
clang=$(ls -d ~/.cache/buster/benchpress-clang/*/bin | head -1)/clang
echo "tree: $tree at $(git -C "$W/$tree" rev-parse --short HEAD) with $(git -C "$W/$tree" status --short | tr '\n' ' ')"
ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -6
./build.sh --config Release 2>&1 | tail -2
"$clang" -dM -E -march=native -fwrapv -funsigned-char -x c /dev/null > build/predefines.h
./build/compiler parse -fsyntax-only -march=native -Isrc -fwrapv -funsigned-char --predefines build/predefines.h src/buster/compiler/main.c > /dev/null 2> build/selfparse.err; echo "parse: status $? $(head -c 300 build/selfparse.err)"
./build/compiler -fsyntax-only -march=native -Isrc -fwrapv -funsigned-char -fno-strict-aliasing -Wall -Werror src/buster/compiler/main.c > /dev/null 2> build/selfcheck.err; echo "check: status $? $(head -c 600 build/selfcheck.err)"
./build/compiler test-call-graph 2>&1 | tail -1
./build.sh check-call-graph --config Release 2>&1 | tail -1
./build/compiler test-tape 2>&1 | tail -2
mkdir -p "$W/run" && cd "$W/run"
"$W/$tree/build/compiler" -c --tape "$W/cases/r154.c" -o r154.product.o && echo "product: $(readelf -p .comment r154.product.o | grep -o 'buster tape')" && "$clang" -O0 -c "$W/cases/r154_main.c" -o r154_main.o && "$clang" r154.product.o r154_main.o -o r154.product.exe && "$clang" -O0 -fwrapv -w "$W/cases/r154.c" r154_main.o -o r154.clang.exe && echo "r154 product: $(./r154.product.exe | tr '\n' ' ')" && echo "r154 clang:   $(./r154.clang.exe | tr '\n' ' ')"
VF="-march=x86-64-v4 -maes -mgfni -mvaes -mavx512vbmi -mavx512vbmi2 -mavx512vpopcntdq -mavx512bitalg -mavx512vnni"
S="-I$W/$tree/src -fwrapv -funsigned-char -fno-strict-aliasing -Wall -Werror"
"$clang" -O1 -g $VF $S "$W/tt_main.c" -o tt-vector && echo "vector: $(./tt-vector | tail -1)"
"$clang" -O1 -g -march=native $S -fsanitize=address,undefined -fno-sanitize-recover=all "$W/tt_main.c" -o tt-asan && echo "asan+ubsan: $(./tt-asan 2>&1 | tail -1)"
"$clang" -O1 -g -march=native $S -fsanitize=memory -fno-sanitize-recover=all "$W/tt_main.c" -o tt-msan && echo "msan: $(./tt-msan 2>&1 | tail -1)"
"$clang" -O1 -g -march=native $S -fsanitize=thread "$W/tt_main.c" -o tt-tsan && echo "tsan: $(./tt-tsan 2>&1 | tail -1)"
cd "$W/$tree" && echo "analyzer: $("$clang" $VF -O3 -Isrc -fwrapv -funsigned-char -fno-strict-aliasing -Wall -Werror --analyze -Xanalyzer -analyzer-output=text -Xclang -analyzer-werror -ferror-limit=0 -fno-color-diagnostics src/buster/compiler/c_tape.c -o /dev/null 2>&1 | grep -cE '(error|warning): ') findings"
ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -6
