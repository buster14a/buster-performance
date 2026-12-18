#!/bin/sh
# wf_gates for #5398: --linker built vs --linker clang, one gate per lock grant, same tree and binaries.
set -u
D=~/buster-fast-bench/5398-claude
R=$D/src
CT=~/buster-fast-bench/4332-claude/build/c-testsuite/tests/single-exec
LUA=~/buster-fast-bench/census-5321-5287/corpora/lua-5.4.8/src
LS=~/buster-fast-bench/census-5321-5287/corpora/lua_scripts
RAD=~/buster-fast-bench/census-5254-5282-5289/corpora/rad
export EXCLUSIVE_OWNER=claude-5398 EXCLUSIVE_TITLE="wf_gates: link with buster-ld" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/5398
T=/dev/shm/wf_gates_5398
G=$D/wf_gates
L=$D/logs
mkdir -p $L
rm -rf $T
cd $R || exit 1
~/buster-fast-bench/exclusive.sh timeout -k 5 300 clang -O2 -Wall -Wextra -Werror tools/wavefront/wf_gates.c -o $G || exit 1
run() # gate linker tag
{
    ~/buster-fast-bench/exclusive.sh timeout -k 5 900 $G --only $1 --linker $2 --repo $R --tmp $T --keep-tmp --ctest $CT --lua $LUA --lua-scripts $LS --rad $RAD > $L/$1-$3.log 2>&1
    rc=$?
    echo "== $1 $3 rc=$rc $(grep -E 'GATE \[' $L/$1-$3.log | tail -1)"
    grep -E "FAIL|PASS" $L/$1-$3.log | grep -v "==>" | tail -3
    return $rc
}
run build built built || exit 1
for g in self tile ctest sqlite lua musl rad san; do
    run $g built built || exit 1
    run $g clang clang || exit 1
done
run ctest built built2
run ctest clang clang2
run build clang clang
echo ALL-GATES-DONE
