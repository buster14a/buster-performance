#!/bin/bash
# #5730's `sqlite` and `self` inputs, made as its prep.sh makes them, and a zstd version (zs) of each; then each link's
# command line from the clang driver's own ld line, as its linkargs.sh does.
set -u
D=$HOME/buster-fast-bench/5847-claude
C=/var/lib/buster-9700x/corpora/preprocessor-391e729af658/sqlite
T=$(ls -d $HOME/.cache/buster/benchpress-clang/*/bin | head -1)
cd $D || exit 1
mkdir -p inputs/{sqlite,self}/{none,zl,zs} results
{ $T/clang --version | head -1; $T/llvm-objcopy --version | head -2; /usr/bin/clang --version | head -1; } > results/versions.txt 2>&1
for f in shell sqlite3; do
    $T/clang -O2 -g -c $C/$f.c -o inputs/sqlite/none/$f.o || exit 1
done
ninja -C inputs-tree/build/cmake/native -f build-Release.ninja -t commands Release/compiler.link 2>/dev/null | tail -1 > results/self-link-command.txt || exit 1
n=0
for o in $(tr ' ' '\n' < results/self-link-command.txt | grep -a '\.o$'); do
    cp "inputs-tree/build/cmake/native/$o" inputs/self/none/$(printf '%03d' $n)-$(basename $o) || exit 1
    n=$((n + 1))
done
echo "self objects: $n"
for input in sqlite self; do
    for o in inputs/$input/none/*.o; do
        $T/llvm-objcopy --decompress-debug-sections $o || exit 1
        $T/llvm-objcopy --compress-debug-sections=zlib $o inputs/$input/zl/$(basename $o) || exit 1
        $T/llvm-objcopy --compress-debug-sections=zstd $o inputs/$input/zs/$(basename $o) || exit 1
    done
    du -sb inputs/$input/*
done
sha256sum inputs/*/*/*.o > results/inputs.sha256
mk()
{
    local name=$1; shift
    local line
    line=$(/usr/bin/clang -### "$@" -o OUTPUT 2>&1 | tail -1)
    eval "local a=($line)"
    printf '%s\n' "${a[@]:1}" | sed "s#inputs/$name/none/#inputs/$name/VARIANT/#" > results/link-$name.args
}
mk sqlite inputs/sqlite/none/shell.o inputs/sqlite/none/sqlite3.o -lm
mk self -static inputs/self/none/*.o -lm -ldl
echo "prep done"
