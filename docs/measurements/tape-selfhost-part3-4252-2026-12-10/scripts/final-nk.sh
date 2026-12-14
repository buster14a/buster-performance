#!/bin/bash
# final-nk.sh: the checks on the PR's tree c3892e75a (build/p3-wt), after the zen5 builds: CI's five tape sections on
# the Develop build, then on ASan and MSan Release builds (reports in OUT.reports/), the call graph check, and the
# partial stage 2 (stage2p3.sh) by the Develop build.
set -u
L=/home/user/buster/build/selfhost-4252
P=/home/user/buster/build/p3-wt
until grep -q "zen5-mainfix done\|fix build=[1-9]" "$L/zen5-mainfix.out"; do sleep 20; done
[ "$(git -C "$P" rev-parse HEAD)" = "$(git -C "$P" rev-parse c3892e75a)" ] || { echo "p3-wt is not at c3892e75a"; exit 1; }
git -C "$P" status --short | grep -v '^??' && { echo "p3-wt has changes"; exit 1; }
JOBS=4 "$L/rowsp3.sh" "$P/build/compiler" "$L/rows-nk-develop.out"; echo "develop rows done $(date -u +%T)"
for san in address memory; do
    (cd "$P" && BUSTER_SANITIZER=$san ./build.sh --config Release --jobs 4 > "$L/nk-$san-build.log" 2>&1); echo "$san build=$? $(date -u +%T)"
    JOBS=4 "$L/rowsp3.sh" "$P/build/cmake/native-$san-O3/Release/compiler" "$L/rows-nk-$san.out"; echo "$san rows done $(date -u +%T)"
done
(cd "$P" && ./build.sh check-call-graph --config Release > "$L/nk-call-graph.log" 2>&1); echo "call graph=$? $(date -u +%T)"
(cd "$P" && ./build.sh > /dev/null 2>&1); echo "develop republished=$?"
rm -rf "$L/stage2-nk"; "$L/stage2p3.sh" "$P/build/compiler" "$L/stage2-nk" > "$L/stage2-nk.log" 2>&1; echo "stage2 exit=$? $(date -u +%T)"
cat "$L/stage2-nk/status.txt" 2>/dev/null
echo final-nk done
