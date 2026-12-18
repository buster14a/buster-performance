#!/bin/bash
# run-9700x.sh: the kill test. Each round, and the IBS capture, is its own exclusive.sh hold.
set -u
KT=${KT:-$HOME/llvm-host-isa-kt}
ROUNDS=${ROUNDS:-11}
export ARMS=${ARMS:-v3 v4 v4s}     # first arm = reference
export IBS_ARM=${IBS_ARM:-v4}
OUT=$KT/results/$(date -u +%Y%m%dT%H%M%SZ)
mkdir -p $OUT
export KT
export EXCLUSIVE_OWNER=${EXCLUSIVE_OWNER:-llvm-host-isa-kt}
export EXCLUSIVE_TITLE=${EXCLUSIVE_TITLE:-"LLVM host AVX-512 tier kill test"}
export EXCLUSIVE_LINK=${EXCLUSIVE_LINK:-https://github.com/buster14a/buster/issues/5446}
for arm in $ARMS; do
    chmod +x $KT/arms/$arm/bin/clang-23 $KT/arms/$arm/bin/lld
    $KT/arms/$arm/bin/clang-23 --version > /dev/null || { echo "arm $arm does not run"; exit 1; }
done
(cd $KT && sha256sum -c SHA256SUMS > $OUT/staged.sha256.check) || { echo "staged files differ from SHA256SUMS"; exit 1; }
if [ ! -f $KT/inputs/lld-repro/response.txt ]; then
    ~/buster-fast-bench/exclusive.sh bash -c "cd $KT/inputs && rm -rf lld-repro clang-link && tar -xf clang-link.tar && mv clang-link lld-repro" || { echo "cannot unpack the LLD input"; exit 1; }
fi
# Round 0 warms every input and is not counted.
for ((r = 0; r <= ROUNDS; r++)); do
    ~/buster-fast-bench/exclusive.sh bash $KT/scripts/round.sh $r $OUT $ARMS || echo "round $r failed" >> $OUT/errors.txt
done
~/buster-fast-bench/exclusive.sh bash $KT/scripts/ibs.sh $OUT $IBS_ARM
$KT/kt_summary $OUT $ROUNDS $ARMS > $OUT/summary.txt
for w in sqlite lld; do
    $KT/kt_ibs_share $KT/$IBS_ARM-avx512-addresses.txt $OUT/ibs-$w.txt > $OUT/ibs-share-$w.txt
done
cat $OUT/summary.txt $OUT/ibs-share-*.txt
echo "results in $OUT"
