#!/bin/bash
# prep2.sh: #4871's buster-ld, hello.o, and four fresh copies of each build's linker.
D=$HOME/buster-fast-bench/5842-claude
export EXCLUSIVE_OWNER=claude-5842 EXCLUSIVE_TITLE="Linker: rerun #4273's 10-input matrix on current main (#5842)" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/5842
cd $D
(cd trees/p4871 && ~/buster-fast-bench/exclusive.sh timeout -k 15 1200 ./build.sh --config Release --target buster-ld) > logs/build-p4871-ld.log 2>&1; echo "p4871 buster-ld exit $?"
mkdir -p inputs/hello; printf '#include <stdio.h>\nint main(void) { puts("hello"); return 0; }\n' > inputs/hello/hello.c
~/buster-fast-bench/exclusive.sh clang -O2 -c inputs/hello/hello.c -o inputs/hello/hello.o 2>> logs/prep2.err; echo "hello exit $?"
for c in a b c d; do for b in main p4871; do cp --reflink=never trees/$b/build/cmake/native/Release/buster-ld bin/$b-$c; done; done
sha256sum bin/*; python3 scripts/lists5842.py $D buster-link-command.txt; wc -l lists/*; mkdir -p results/check
for b in main p4871; do bin/$b-a --version; done
echo finished
