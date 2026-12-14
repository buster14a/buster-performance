#!/usr/bin/env bash
# usage: verify.sh -- builds the fix and the #4982+fix trees, then each check under its own lock hold
D=$HOME/buster-fast-bench/4961-erff-claude; cd "$D" || exit 1; L="$D/r/verify6.log"; : > "$L"
step() { echo "=== $*" >> "$L"; "$D/lock.sh" 900 "$@" >> "$L" 2>&1; echo "--- rc=$?" >> "$L"; }
step ./build.sh fix bin/fix6
step ./build.sh pool bin/pool6
step ./orders.sh $D/bin/fix6/buster-wf-cc $D/r/fix6-orders
step ./bvs.sh $D/bin/fix6/buster-wf-cc $D/r/fix6-bvs
step ./bvs.sh $D/bin/pool6/buster-wf-cc $D/r/pool6-bvs
step ./objcmp.sh $D/bin/base/buster-wf-cc $D/bin/fix6/buster-wf-cc $D/r/objcmp6
step ./timing.sh $D/bin/base/buster-wf-cc $D/bin/fix6/buster-wf-cc $D/r/timing6 21
echo "=== gates" >> "$L"
rm -rf "$D/gates-tmp6"; cd "$D/fix"
for g in build self tile ctest sqlite lua musl rad san; do
  "$D/lock.sh" 900 "$D/bin/fix6/wf_gates" --only $g --tmp "$D/gates-tmp6" --keep-tmp >> "$L" 2>&1 || { echo "GATE $g FAILED" >> "$L"; break; }
done
echo DONE >> "$L"
