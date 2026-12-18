#!/bin/bash
# stage.sh WORK STAGE [ARM=DIR ...]: assemble the 9700X staging tree from the container builds.
# DIR (relative to WORK) holds the arm's clang-23 and lld. Default: the first (non-PGO) kill test.
set -eu
K=$1; S=$2; shift 2
SPECS=("$@")
[ ${#SPECS[@]} -eq 0 ] && SPECS=(v3=build-v3/bin v4=build-v4/bin v4s=v4s)
rm -rf $S; mkdir -p $S/arms $S/common/clang $S/inputs $S/scripts
for spec in "${SPECS[@]}"; do
    arm=${spec%%=*}; src=$K/${spec#*=}
    mkdir -p $S/arms/$arm/bin $S/arms/$arm/lib
    for t in clang-23 lld; do
        llvm-objcopy-23 --strip-debug $src/$t $S/arms/$arm/bin/$t     # keeps .symtab, code and layout unchanged
    done
    ln -s lld $S/arms/$arm/bin/ld.lld
    ln -s ../../../common/clang $S/arms/$arm/lib/clang
    if [ -f $K/$arm-avx512-addresses-clang.txt ]; then
        cat $K/$arm-avx512-addresses-clang.txt $K/$arm-avx512-addresses-lld.txt | sort -u > $S/$arm-avx512-addresses.txt
    fi
done
cp -r $K/build-v3/lib/clang/23 $S/common/clang/23
cp $K/in/sqlite-amalgamation-3550000/sqlite3.c $S/inputs/
cp $K/in/clang-link.tar $S/inputs/
cp $K/rusage_run $K/kt_summary $K/kt_ibs_share $S/
D=$(cd $(dirname $0) && pwd)
cp $D/round.sh $D/ibs.sh $D/run-9700x.sh $S/scripts/
(cd $S && find . -type f ! -name SHA256SUMS -print0 | sort -z | xargs -0 sha256sum > SHA256SUMS)
