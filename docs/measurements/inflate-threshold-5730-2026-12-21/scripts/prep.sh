#!/bin/bash
# Prepare the census record's valid compressed debug inputs and census tool in this task directory.
set -u
D=$HOME/buster-fast-bench/5730-opencode
C=/var/lib/buster-9700x/corpora/preprocessor-391e729af658/sqlite
T=$(ls -d $HOME/.cache/buster/benchpress-clang/*/bin | head -1)
cd $D || exit 1
mkdir -p inputs/sqlite/{none,zl,gcc-gz} inputs/self/{none,zl,zg} inputs/tools/{none,zl,zg} bin results
{
$T/clang --version | head -1; $T/llvm-objcopy --version | head -2; objcopy --version | head -1; gcc --version | head -1; as --version | head -1
} > results/versions.txt 2>&1
for f in shell sqlite3; do
    [ -f inputs/sqlite/none/$f.o ] || $T/clang -O2 -g -c $C/$f.c -o inputs/sqlite/none/$f.o || exit 1
    [ -f inputs/sqlite/gcc-gz/$f.o ] || gcc -O2 -g -gz=zlib -c $C/$f.c -o inputs/sqlite/gcc-gz/$f.o || exit 1
done
# buster's own objects: the compiler executable's, from its link line.
ninja -C tree/build/cmake/native -f build-Release.ninja -t commands Release/compiler.link 2>/dev/null | tail -1 > results/self-link-command.txt || exit 1
tr ' ' '\n' < results/self-link-command.txt | grep -a '\.o$' > results/self-objects.txt
echo "-lm -ldl" > results/self-libs.txt
n=0
while read -r o; do
    [ -f "tree/build/cmake/native/$o" ] || { echo "missing $o"; exit 1; }
    cp "tree/build/cmake/native/$o" inputs/self/none/$(printf '%03d' $n)-$(basename $o) || exit 1
    n=$((n + 1))
done < results/self-objects.txt
echo "self objects: $n"
if [ ! -d inputs/tools/none ] || [ -z "$(ls -A inputs/tools/none)" ]; then
    n=0
    for f in tree/tools/*/*.c tree/tools/*.c; do
        [ -f "$f" ] || continue
        if $T/clang -O2 -g -w -march=znver5 -I tree/src -I tree -c $f -o inputs/tools/none/$(printf '%03d' $n)-$(basename $f .c).o 2> /dev/null; then n=$((n + 1)); fi
    done
    echo "tools compiled: $n"
fi
for input in sqlite self tools; do
    for o in inputs/$input/none/*.o; do
        base=$(basename $o)
        if [ ! -f inputs/$input/zl/$base ]; then
            $T/llvm-objcopy --decompress-debug-sections $o || exit 1
            $T/llvm-objcopy --compress-debug-sections=zlib $o inputs/$input/zl/$base || exit 1
        fi
        if [ $input != sqlite ] && [ ! -f inputs/$input/zg/$base ]; then
            objcopy --compress-debug-sections=zlib $o inputs/$input/zg/$base || exit 1
        fi
    done
    du -sb inputs/$input/*
done
flags="-g -march=native -fwrapv -funsigned-char -fno-strict-aliasing -fno-stack-protector -O3"
echo "census flags: $flags"
$T/clang $flags -Wall -Wextra -I tree/src scripts/census.c -lz -o bin/census || exit 1
sha256sum bin/census inputs/*/*/*.o > results/inputs.sha256
echo "prep done"
