#!/usr/bin/env bash
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Read existing #7005 samples locally. This never starts a benchmark or downloads results.
set -euo pipefail
export LC_ALL=C GIT_NO_LAZY_FETCH=1 GIT_NO_REPLACE_OBJECTS=1
if [[ $# != 4 ]]; then
    echo "usage: bash published.sh BUSTER_REPO PERFORMANCE_REPO MAIN_BUILD NEW_DIRECTORY" >&2
    exit 2
fi
repo=$(realpath -e -- "$1")
perf=$(realpath -e -- "$2")
compiler=$(realpath -e -- "$3/buster-opt")
out=$(realpath -m -- "$4")
head=a123f711b781967ab47ec00a3bfc6295ecdba452
results=e30a2ecc615daa19bdf43271f555d9daf2809d5c
dir=docs/measurements/wavefront-o1-types-2026-12-30
blob() { git -c protocol.allow=never -C "$perf" cat-file blob "$results:$dir/$1"; }
mkdir -- "$out"
cd "$out"
git -c protocol.allow=never -C "$repo" archive "$head" src |tar -xf -
cat > read.c <<'END'
#define main benchmark_main
#include <buster/tools/dev/bench.c>
#undef main
int main(int argc, char** argv)
{
    if (argc != 2) return 2;
    const WfsSettings cfg = wfs_settings(argv[1]);
    return wfs_print(argv[1], &cfg);
}
END
clang -std=gnu17 -O1 -Isrc read.c -lm -o read
blob ARCHIVED.tsv > archived
for arm in sweep-opt sweep-cc sweep-cxx; do
    mkdir "$arm"
    for file in manifest machine report.txt; do blob "$arm/$file" > "$arm/$file"; done
    grep -q "$head" "$arm/manifest"
    if [[ $arm == sweep-cxx ]]; then
        blob "$arm/raw.tar.xz" > "$arm/raw.tar.xz"
    else
        read -r hash commit < <(awk -v path="$arm/raw.tar.xz" '$1==path {print $3,$4}' archived)
        [[ $(git -C "$perf" rev-parse "$commit:$dir/$arm/raw.tar.xz") == "$hash" ]]
        git -c protocol.allow=never -C "$perf" cat-file blob "$hash" > "$arm/raw.tar.xz"
    fi
    tar -C "$arm" -xJf "$arm/raw.tar.xz"
    ./read "$arm" > "$arm/offline"
    # The upstream command appends the revision and executable receipts after wfs_print.
    head -c "$(wc -c < "$arm/offline")" "$arm/report.txt" |cmp - "$arm/offline"
    printf 'PASS %s, %d placement files, report matched\n' "$arm" "$(find "$arm/raw" -name '*.raw' |wc -l)"
    awk '$1=="evidence" && $2=="result" { print $4, $5, $6, $7 }' "$arm/offline"
done

# Recompute the reviewer's speedtest1 comparison without rounding the three ratios first.
for p in 0 1 2; do
    blob "runtime/runs.$p.tsv" > "runs.$p"
    awk -F '\t' 'NR>1 && ($13!=$14 || $16!=$17 || $13==0 || $16==0) {exit 1}
                 END{if(NR!=401)exit 1}' "runs.$p"
    for arm in base head; do
        awk -F '\t' -v a="$arm" '$1=="mix1" && $6==a {print $12}' "runs.$p" |sort -n > "$arm.$p"
        [[ $(wc -l < "$arm.$p") == 25 ]]
    done
    awk -v p="$p" -v h="$(sed -n 13p "head.$p")" -v b="$(sed -n 13p "base.$p")" \
        'BEGIN{printf "%d %.0f %.0f %.12f\n",p,b,h,h/b}'
done > mix
cat mix
sort -nk4 mix |awk 'NR==2 {printf "speedtest1 cycles median %.6f\n",$4} NR==3 {printf "slowest %.6f\n",$4}'

# The two exact scope regression cases from that review, compiled by the later production snapshot.
sys=(-isystem "$(clang -print-resource-dir)/include" -isystem /usr/include/x86_64-linux-gnu -isystem /usr/include)
for name in next-function block-prototype; do
    blob "programs/$name.c" > "$name.c"
    clang -std=gnu17 -w -O0 -no-pie "$name.c" -o ref
    ./ref > expected
    for o in 1 2 3; do
        for tile in 0 64; do
            "$compiler" -std=gnu17 -w -c "-O$o" --opt-verify --tile-target "$tile" "${sys[@]}" "$name.c" -o test.o
            clang -no-pie test.o -o test
            ./test > actual
            cmp expected actual
        done
    done
    printf 'PASS %s, six configurations, output %s\n' "$name" "$(cat expected)"
done
