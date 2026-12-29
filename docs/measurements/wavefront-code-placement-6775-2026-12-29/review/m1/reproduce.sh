#!/usr/bin/env bash
# From buster. Arguments: empty output directory, path of a built buster-ld.
set -euo pipefail
export LC_ALL=C
recipe=$(dirname "$(realpath "$0")")
ld=$(realpath "$2")
test -x "$ld"
mkdir -p "$1"
out=$(realpath "$1")
test -z "$(ls -A "$out")"

m1=744e18583d4b9c126f068af53d27be0e6a6d588c
before=ec705ec455703c51f87d8d6204a8f41631505d22
layout=7000ba52ac8aa0e466375d70e03a17266242c4fa
mkdir "$out"/{tree,src-base,head,base,bin}
git archive "$m1" | tar -xf - -C "$out/tree"
git archive "$before" | tar -xf - -C "$out/src-base"
ln -s tree "$out/src-head"
for side in base head; do
    tree="$out/src-$side"
    git archive "$layout" src/buster/app/{cc.ld,drivers.flags} | tar -xf - -C "$tree"
    (cd "$tree" && BUSTER_HOST_ARCH=znver5 ./build.sh print-host-flags) | tr '\0' ' ' > "$out/$side.host"
    test -s "$out/$side.host"
    dirname "$(command -v clang)" > "$out/$side.path"
done
git archive "$layout" src/buster/tools/dev/{bench_sweep,bench_builds}.c | tar -xf - -C "$out/tree"
git show "$m1:src/buster/app/drivers.flags" | sed -n 's/^buster-cc link //p' > "$out/parent-link"
cp "$recipe"/{check.c,dbg.ld,line.c} "$out/"
cd "$out"
(
    cd tree
    git apply --no-index --unidiff-zero "$recipe/test.patch"
    sed -n 's/^buster-cc link //p' src/buster/app/drivers.flags > ../link
    cat src/buster/app/cc.ld ../dbg.ld > ../combined.ld
    clang -O2 src/tests/compiler/gates.c -o ../bin/wf_gates
)
clang -O2 -Wall -Wextra -Werror check.c -o bin/check -lm
bin/check "$out" > result.log 2>&1 || { tail -30 result.log; exit 1; }
tail -2 result.log
section=.text.wf_dbg_unlikely._z
llvm-objcopy -O binary --only-section="$section" head/wf_cc_dbg.o tail.bin
test -s tail.bin
truncate -s +4160 tail.bin
llvm-objcopy --update-section="$section=tail.bin" head/wf_cc_dbg.o head/dbg4160.o
llvm-objcopy -O binary --only-section="$section" head/dbg4160.o check.bin
cmp tail.bin check.bin
bash "$recipe/verify.sh" "$ld"
