#!/bin/bash
# final-nk2.sh: final-nk.sh's remaining steps after its chain was stopped at the background time limit (develop rows,
# the ASan build and rows, and the MSan build had finished): MSan rows, the call graph check, the Develop build
# republished, and the partial stage 2.
set -u
L=/home/user/buster/build/selfhost-4252
P=/home/user/buster/build/p3-wt
[ "$(git -C "$P" rev-parse HEAD)" = "$(git -C "$P" rev-parse c3892e75a)" ] || { echo "p3-wt is not at c3892e75a"; exit 1; }
git -C "$P" status --short | grep -v '^??' && { echo "p3-wt has changes"; exit 1; }
JOBS=4 "$L/rowsp3.sh" "$P/build/cmake/native-memory-O3/Release/compiler" "$L/rows-nk-memory.out"; echo "memory rows done $(date -u +%T)"
(cd "$P" && ./build.sh check-call-graph --config Release > "$L/nk-call-graph.log" 2>&1); echo "call graph=$? $(date -u +%T)"
(cd "$P" && ./build.sh > /dev/null 2>&1); echo "develop republished=$?"
rm -rf "$L/stage2-nk"; "$L/stage2p3.sh" "$P/build/compiler" "$L/stage2-nk" > "$L/stage2-nk.log" 2>&1; echo "stage2 exit=$? $(date -u +%T)"
cat "$L/stage2-nk/status.txt" 2>/dev/null
echo final-nk done
