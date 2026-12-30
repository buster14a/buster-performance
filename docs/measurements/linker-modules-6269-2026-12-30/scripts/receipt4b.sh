#!/bin/bash
# receipt4b.sh BASE RECORD [PART...]: 4b's reports for its receipt, HEAD of wt-mod4b against BASE. Parts: move code hot linked cxx objects make check
S=/tmp/claude-0/s/807251852245/scratchpad; W=${W:-/home/user/wt-mod4b}; cd $W || exit 1; B=$(git rev-parse "$1^{commit}") R=$2; shift 2; mkdir -p $R $S/r4b; X=$S/r4b
export PATH=$(ls -d ~/.cache/buster/toolchain/*/llvm-23.1.4)/bin:$PATH; export CLANG=$(command -v clang); F="-std=c17 -O2 -Wall -Wextra -Werror"
run() { local n=$1; shift; "$@" > $R/$n.report 2> $X/$n.err; echo "$(date -u +%T) $n: exit $?, $(grep -c '^evidence' $R/$n.report) lines of evidence; $(tail -1 $X/$n.err | cut -c1-120)"; }
for p in ${*:-move code hot linked cxx objects make check}; do case $p in
move) clang $F src/buster/tools/ci/restructure.c -o $X/restructure; clang $F src/buster/tools/ci/receipt.c -o $X/receipt
    run move $X/receipt run /dev/stdout move left $X/restructure check .; run again $X/receipt run /dev/stdout move again bash $S/m4a/again4b.sh $X/restructure;;
code) clang $F src/buster/tools/ci/same-code.c -o $X/same-code; rm -rf $X/strict; run code $X/same-code --strict revisions $X/strict $B HEAD;;
hot) rm -rf $X/built; run hot $X/same-code revisions $X/built $B HEAD;;
linked) clang -O2 src/buster/tools/dev/bench.c -o $X/wf_bench -lm; run linked $X/wf_bench --linker outputs $X/built ${LINKER:-build/linker-4b};;
cxx) grep -n "wf_cxx_check" docs/commands/cxx.md | head -2; clang $F -Isrc src/tests/compiler/cxx/check.c -o $X/wf_cxx_check && run cxx $X/wf_cxx_check --same $X/built src/samples/compiler/cxx;;
objects) clang $F src/tests/compiler/gates.c -o $X/wf_gates -lm; rm -rf /dev/shm/r4b; run objects $X/wf_gates --only build,objcheck --parent-cc $X/built/base.out/buster-cc --parent-opt $X/built/base.out/buster-opt --inputs /tmp/wf-inputs --tmp /dev/shm/r4b; rm -rf /dev/shm/r4b;;
make) $X/receipt make $R $B HEAD;;
check) $X/receipt check $R --base-commit $B --base-tree $(git rev-parse "$B^{tree}") --tree $(git rev-parse "HEAD^{tree}") 2>&1 | tail -${LINES_SHOWN:-30};;
esac; done
