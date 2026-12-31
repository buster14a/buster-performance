#!/bin/bash
# reports.sh TREE BASE RECORD WORK INPUTS [PART...]: the reports for the receipt of buster#7014 (docs/commands/receipt.md), of TREE's HEAD against BASE, into RECORD.
#   TREE    a checkout of buster with nothing changed, which nobody edits meanwhile: a report from an edited one is refused
#   BASE    main's commit, which HEAD contains
#   WORK    an empty directory for what is built. INPUTS: `fetch-pinned wavefront INPUTS`
#   PART    move code hot linked cxx objects make check, in this order. hot builds what the three behind it read. Default: all
# CI's clang has to be first on PATH. `linked` needs `wf_bench --linker build WORK/linker INPUTS HEAD` before, with BUSTER_LINKER_BASE=BASE. The build times
# come from the 9700X: wf_bench --build-times report DIR > RECORD/times.report, before `make`. About 10 minutes on 4 CPUs.
[ $# -ge 5 ] || { sed -n '2,8p' "$0"; exit 2; }
SELF=$(realpath "$0") R=$(realpath "$3") X=$(realpath "$4") I=$(realpath "$5"); cd "$1" || exit 1; B=$(git rev-parse "$2^{commit}") || exit 1; shift 5
[ -z "$(git status --porcelain)" ] || { echo "the tree has changes"; exit 1; }
git merge-base --is-ancestor $B HEAD || { echo "HEAD doesn't contain BASE"; exit 1; }
export CLANG=$(command -v clang); F="-std=c17 -O2 -Wall -Wextra -Werror"
run() { local n=$1; shift; "$@" > $R/$n.report 2> $X/$n.err; echo "$(date -u +%T) $n: exit $?, $(grep -c '^evidence' $R/$n.report) lines of evidence; $(tail -1 $X/$n.err | cut -c1-120)"; }
again() { local t; t=$(mktemp -d); git worktree add -q --detach $t/w HEAD; (cd $t/w && $X/restructure apply . > $t/log 2>&1 && [ -z "$(git status --porcelain)" ]); local r=$?; git worktree remove --force $t/w; rm -r $t; return $r; }
[ "$PART" = again ] && { again; exit; }
clang $F src/buster/tools/ci/restructure.c -o $X/restructure && clang $F src/buster/tools/ci/receipt.c -o $X/receipt && clang $F src/buster/tools/ci/same-code.c -o $X/same-code || exit 1
for p in ${*:-move code hot linked cxx objects make check}; do case $p in
move) run move $X/receipt run /dev/stdout move left $X/restructure check .
    run again $X/receipt run /dev/stdout move again env PART=again bash $SELF . $B $R $X $I;;
code) run code $X/same-code --strict revisions $X/strict $B HEAD;;
hot) run hot $X/same-code revisions $X/built $B HEAD;;
linked) clang -O2 src/buster/tools/dev/bench.c -o $X/wf_bench -lm && run linked $X/wf_bench --linker outputs $X/built $X/linker;;
cxx) clang $F -Isrc src/tests/compiler/cxx/check.c -o $X/wf_cxx_check && run cxx $X/wf_cxx_check --same $X/built src/samples/compiler/cxx;;
objects) clang $F src/tests/compiler/gates.c -o $X/wf_gates -lm && mkdir -p $X/gates && run objects $X/wf_gates --only build,objcheck \
    --parent-cc "$X/built/base.out/buster-cc" --parent-opt "$X/built/base.out/buster-opt" \
    --candidate-cc "$X/built/head.out/buster-cc" --candidate-opt "$X/built/head.out/buster-opt" --inputs "$I" --tmp "$X/gates";;
make) $X/receipt make $R $B HEAD;;
check) $X/receipt check $R --base-commit $B --base-tree $(git rev-parse "$B^{tree}") --tree $(git rev-parse "HEAD^{tree}") 2>&1 | grep -v "the queue doesn't start\|9700X's jobs\|own run audits\|files that it watches\|started by hand";;
esac; done
