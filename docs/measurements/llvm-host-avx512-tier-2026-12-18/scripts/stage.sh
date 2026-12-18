#!/bin/bash
# stage.sh KTBUILD STAGE: assemble the 9700X staging tree from the container builds.
set -eu
K=$1; S=$2
rm -rf $S; mkdir -p $S/arms $S/common/clang $S/inputs $S/scripts
for arm in v3 v4 v4s; do
    mkdir -p $S/arms/$arm/bin $S/arms/$arm/lib
    case $arm in
        v4s) src=$K/v4s ;;
        *) src=$K/build-$arm/bin ;;
    esac
    for t in clang-23 lld; do
        llvm-objcopy-23 --strip-debug $src/$t $S/arms/$arm/bin/$t     # keeps .symtab, code and layout unchanged
    done
    ln -s lld $S/arms/$arm/bin/ld.lld
    ln -s ../../../common/clang $S/arms/$arm/lib/clang
done
cp -r $K/build-v3/lib/clang/23 $S/common/clang/23
cp $K/in/sqlite-amalgamation-3550000/sqlite3.c $S/inputs/
cp $K/in/clang-link.tar $S/inputs/
cp $K/rusage_run $K/kt_summary $K/kt_ibs_share $S/
cat $K/v4-avx512-addresses-clang.txt $K/v4-avx512-addresses-lld.txt | sort -u > $S/v4-avx512-addresses.txt
D=$(cd $(dirname $0) && pwd)
cp $D/round.sh $D/ibs.sh $D/run-9700x.sh $S/scripts/
(cd $S && find . -type f ! -name SHA256SUMS -print0 | sort -z | xargs -0 sha256sum > SHA256SUMS)
