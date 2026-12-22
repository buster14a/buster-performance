#!/bin/bash
# The final gate, each hold one paired comparison: final.sh COMMIT. Builds the head; `cppmid` is `cpp` with 7 of its
# units, whose stored bytes don't pay for 8 lanes, so that its section headers are weighed.
D=$HOME/buster-fast-bench/5847-claude
cd $D || exit 1
git -C tree fetch -q origin claude/modest-volta-2hkaqh && git -C tree checkout -q $1 || exit 1
scripts/hold.sh build-head-$1 bash -c "cd $D/tree && ./build.sh --config Release"
cp tree/build/compiler bin/compiler-head || exit 1
{ git -C tree rev-parse HEAD; sha256sum bin/compiler-head; } >> results/builds.txt
T=$(ls -d $HOME/.cache/buster/benchpress-clang/*/bin | head -1)
$T/clang -O2 scripts/sweep.c -o bin/sweep || exit 1
mkdir -p inputs/cppmid/none
printf '#include <string>\n%s\nint main() { return %s == 0; }\n' "$(for i in 1 2 3 4 5 6 7; do echo "int unit$i(const std::string&);"; done)" "$(for i in 1 2 3 4 5 6 7; do printf 'unit%s("abc1") + ' $i; done)0" > inputs/cppmid/main.cc
/usr/bin/clang++ -O1 -c inputs/cppmid/main.cc -o inputs/cppmid/none/main.o || exit 1
for i in 1 2 3 4 5 6 7; do cp inputs/cpp/none/unit$i.o inputs/cppmid/none/; done
grep -vE '/unit(8|9|10|11|12)\.o$' results/link-cpp.args | sed 's#inputs/cpp/#inputs/cppmid/#' > results/link-cppmid.args
sha256sum inputs/{hello,cpp,cppmid}/none/*.o >> results/inputs.sha256
for i in hello sqlite cppmid cpp; do scripts/hold.sh stages2-$i scripts/stages.sh $i 400; done
for hold in 1 2 3; do
    scripts/hold.sh final-hello-$hold scripts/gate.sh final hello $hold 4000 none 0
    scripts/hold.sh final-cppmid-$hold scripts/gate.sh final cppmid $hold 1500 none 0
    scripts/hold.sh final-cpp-$hold scripts/gate.sh final cpp $hold 1500 none 0
    scripts/hold.sh final-sqlite-$hold scripts/gate.sh final sqlite $hold 3000 none 0
    scripts/hold.sh final-self-$hold scripts/gate.sh final self $hold 1500 none 0
    scripts/hold.sh finalz-sqlite-$hold scripts/gate.sh finalz sqlite $hold 400 "zl zs" 0
    scripts/hold.sh finalz-self-$hold scripts/gate.sh finalz self $hold 400 "zl zs" 0
done
touch results/final.done
