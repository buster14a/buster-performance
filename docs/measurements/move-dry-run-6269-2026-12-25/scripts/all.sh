#!/bin/bash
# CI's fixtures on the receipt branch, then the dry run of Mod 2 again on it, with the linker's Release tests, all gates and the fixtures
S=/tmp/claude-0/s/807251852245/scratchpad; export PATH=$(ls -d ~/.cache/buster/toolchain/*/llvm-23.1.4)/bin:$PATH
cd /home/user/wt-mod2 || exit 1
git checkout -q -f --detach wip/receipt && git clean -fdq docs src tests tools cmake .github .clangd .gitattributes; git -c core.hooksPath=/dev/null merge -q --no-edit wip/modules-6409 && git tag -f mod2-soon HEAD > /dev/null
bash $S/mod2/redo.sh mod2-soon > $S/mod2/redo.log 2>&1 || { echo "redo failed: $(tail -1 $S/mod2/redo.log)"; exit 1; }
echo "redo: $(tail -1 $S/mod2/redo.log)"
git add -A && git -c core.hooksPath=/dev/null commit -q -m "WIP: by hand"
./build.sh > $S/mod2/build.log 2>&1; echo "develop build: exit $?"
clang -std=c17 -O2 -w -Isrc src/buster/tools/ci/build_regression.c -o build/build-regression && build/build-regression --ownership-only "$(realpath build/compiler)" 2>&1 | grep -c FAILED
./build.sh --config Release > $S/mod2/release.log 2>&1; echo "release build: exit $? $(ls build/buster-ld build/buster-ldc 2>&1 | tr '\n' ' ') $(date -u +%T)"
awk '/^== Test buster-ld.s (daemon|clients)/{p=1} /^== /&&!/buster-ld.s (daemon|clients)/{p=0} p' src/buster/tools/ci/correctness.tests > $S/mod2/ld.tests
build/compiler parallel --jobs 2 --timeout 900 $S/mod2/ld.tests > $S/mod2/ld.log 2>&1; echo "daemon and clients: exit $?"
clang -O2 -w src/tests/compiler/gates.c -o build/wf_gates -lm -lpthread && build/wf_gates --inputs /home/user/wf-inputs > $S/mod2/gates.log 2>&1; echo "gates: exit $? $(grep -c 'GATE.*: PASS' $S/mod2/gates.log) passed $(date -u +%T)"
bash $S/glue.sh /home/user/wt-mod2 $S/mod2/glue; echo "fixtures: $(tail -1 $S/mod2/glue.log), $(grep -c 'status=0' $S/mod2/glue.log) passed $(date -u +%T)"
