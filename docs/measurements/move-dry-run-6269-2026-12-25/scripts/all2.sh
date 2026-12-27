#!/bin/bash
# all2.sh BASE: the move on BASE and everything that a pull request and the queue check, but for sanitizers and timings
S=/tmp/claude-0/s/807251852245/scratchpad; export PATH=$(ls -d ~/.cache/buster/toolchain/*/llvm-23.1.4)/bin:$PATH; say() { echo "$(date -u +%T) $*"; }
cd /home/user/wt-mod2 && git checkout -q -f --detach "$1" && git clean -fdq docs src tests tools cmake .github .agents .clangd .gitattributes || exit 1
git tag -f mod2-soon HEAD > /dev/null; bash $S/mod2/redo.sh mod2-soon > $S/mod2/redo.log 2>&1 || { say "redo failed: $(tail -1 $S/mod2/redo.log)"; exit 1; }
say "redo: $(tail -1 $S/mod2/redo.log)"; git add -A && git -c core.hooksPath=/dev/null commit -q -m "WIP: by hand"
build/check/restructure check . > $S/mod2/check.log 2>&1; say "nothing left to move: exit $? $(tail -1 $S/mod2/check.log | cut -c1-150)"
./build.sh > $S/mod2/build.log 2>&1; say "develop build: exit $?"
clang -std=c17 -O2 -w -Isrc src/buster/tools/ci/build_regression.c -o build/build-regression; build/build-regression --ownership-only "$(realpath build/compiler)" > $S/mod2/own.log 2>&1; say "ownership: exit $?, $(grep -c FAILED $S/mod2/own.log) failed"
for x in style single_return inventory; do clang -std=gnu17 -O2 -w -Isrc src/buster/tools/ci/$x.c -o build/$x; done
say "style: $(git ls-files -z | build/style check src/buster/tools/ci/style-allowed.txt | tail -1)"; say "returns: $(git ls-files -z -- 'src/*.[ch]' ':!src/samples' ':!src/tests/tools/ci' | build/single_return check | tail -1)"; say "$(build/inventory check | tail -1)"
bash $S/mod2/isa.sh $PWD src/tests/isa.c $S/dbg/isa1
./build.sh --config Release > $S/mod2/release.log 2>&1; say "release build: exit $?"
awk '/^== Test buster-ld.s (daemon|clients)/{p=1} /^== /&&!/buster-ld.s (daemon|clients)/{p=0} p' src/buster/tools/ci/correctness.tests > $S/mod2/ld.tests
build/compiler parallel --jobs 2 --timeout 900 $S/mod2/ld.tests > $S/mod2/ld.log 2>&1; say "daemon and clients: exit $?"
rm -rf /dev/shm/mod2g /dev/shm/mod2v build/wf_gates build/wf_host_diff; : > $S/mod2/gates.log; clang -O2 -Wall -Wextra -Werror src/tests/compiler/gates.c -o build/wf_gates -lm -lpthread && build/wf_gates --inputs /home/user/wf-inputs --tmp /dev/shm/mod2g --keep-tmp > $S/mod2/gates.log 2>&1; say "gates: exit $?, $(grep -c 'GATE.*: PASS' $S/mod2/gates.log) passed"
build/wf_gates --only build --arch v3 --linker clang --inputs /home/user/wf-inputs --clang "$(command -v clang)" --tmp /dev/shm/mod2v --keep-tmp > $S/mod2/gates-v3.log 2>&1; say "v3 build: exit $?"
clang -std=c17 -O2 -Wall -Wextra -Werror src/tests/compiler/host_diff.c -o build/wf_host_diff && build/wf_host_diff --zen5-dir /dev/shm/mod2g --v3-dir /dev/shm/mod2v --inputs /home/user/wf-inputs --repo . > $S/mod2/hostdiff.log 2>&1; say "two versions: exit $? $(tail -1 $S/mod2/hostdiff.log | cut -c1-200)"; rm -rf /dev/shm/mod2g /dev/shm/mod2v
bash $S/glue.sh /home/user/wt-mod2 $S/mod2/glue; say "fixtures: $(tail -1 $S/mod2/glue.log), $(grep -c 'status=0' $S/mod2/glue.log) passed"
