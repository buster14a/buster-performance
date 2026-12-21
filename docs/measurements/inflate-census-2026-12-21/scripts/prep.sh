#!/bin/bash
# One hold: the inputs. SQLite's shell compiled -O2 -g by the build's clang (uncompressed and -gz=zlib) and by gcc
# (-gz=zlib, GNU as's compressor); buster's own Release objects (-g) and its single-file tools (-O2 -g), each
# uncompressed (none), compressed by llvm-objcopy (zl) and by GNU objcopy (zg); and the census tool.
set -u
D=$HOME/buster-fast-bench/inflate-census-claude
C=/var/lib/buster-9700x/corpora/preprocessor-391e729af658/sqlite
T=$(ls -d $HOME/.cache/buster/benchpress-clang/*/bin | head -1)
cd $D || exit 1
{
$T/clang --version | head -1; $T/llvm-objcopy --version | head -2; objcopy --version | head -1; gcc --version | head -1; as --version | head -1
} > results/versions.txt 2>&1
rm -rf inputs; mkdir -p inputs/sqlite/{none,zl,zg,clang-gz,gcc-gz} inputs/self/{none,zl,zg} inputs/tools/{none,zl,zg} bin
for f in shell sqlite3; do
    $T/clang -O2 -g -c $C/$f.c -o inputs/sqlite/none/$f.o || exit 1
    $T/clang -O2 -g -gz=zlib -c $C/$f.c -o inputs/sqlite/clang-gz/$f.o || exit 1
    gcc -O2 -g -gz=zlib -c $C/$f.c -o inputs/sqlite/gcc-gz/$f.o || exit 1
done
# buster's own objects: the compiler executable's, from its link line.
ninja -C tree/build/cmake/native -f build-Release.ninja -t commands Release/compiler.link 2>/dev/null | tail -1 > results/self-link-command.txt
tr ' ' '\n' < results/self-link-command.txt | grep -a '\.o$' > results/self-objects.txt
echo "-lm -ldl" > results/self-libs.txt
n=0
while read -r o; do
    cp tree/build/cmake/native/$o inputs/self/none/$(printf '%03d' $n)-$(basename $o) || exit 1
    n=$((n + 1))
done < results/self-objects.txt
n=0
for f in tree/tools/*/*.c tree/tools/*.c; do
    [ -f "$f" ] || continue
    if $T/clang -O2 -g -w -march=znver5 -I tree/src -I tree -c $f -o inputs/tools/none/$(printf '%03d' $n)-$(basename $f .c).o 2> /dev/null; then n=$((n + 1)); fi
done
echo "tools compiled: $n"
for input in sqlite self tools; do
    for o in inputs/$input/none/*.o; do
        $T/llvm-objcopy --decompress-debug-sections $o || exit 1
        $T/llvm-objcopy --compress-debug-sections=zlib $o inputs/$input/zl/$(basename $o) || exit 1
        objcopy --compress-debug-sections=zlib $o inputs/$input/zg/$(basename $o) || exit 1
    done
    du -sb inputs/$input/*
done
# main.c's flags in the Release build (compile_commands.json), without its defines and -ffunction-sections.
flags="-g -march=native -fwrapv -funsigned-char -fno-strict-aliasing -fno-stack-protector -O3"
echo "census flags: $flags"
$T/clang $flags -Wall -Wextra -I tree/src scripts/census.c -lz -o bin/census || exit 1
sha256sum bin/census inputs/*/*/*.o > results/inputs.sha256
echo "prep done"
