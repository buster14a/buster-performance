#!/bin/bash
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Verify both published streams from f9debacd24 and all 30 fresh pairs.
set -euo pipefail
export LC_ALL=C
r=$(realpath "$(dirname "$0")")
q=$(realpath "$r"/../relink-qualification-7187-2027-01-01)
(cd "$r/.." && sha256sum --quiet -c "$r/checks/inputs.sha256")
w=$(mktemp -d)
trap 'rm -rf -- "$w"' EXIT
cd "$w"
cp "$q"/{focus.tsv,selection.mk,direct.tsv,conditional.tsv,sources.sha256,probes.sha256} .
for stage in original untraced trace; do
    case "$stage" in
        original) prefix=/home/david/buster-fast-bench/7187-neon-relink-01/run; manifest=$q/lists.sha256 ;;
        untraced) prefix=/home/david/buster-fast-bench/7187-ctrl-pair-6b38a4c7; manifest=$r/checks/lists.sha256 ;;
        trace) prefix=/home/david/buster-fast-bench/7187-neon-pair-6b38a4c7; manifest=$r/checks/trace-lists.sha256 ;;
    esac
    mkdir "$stage"
    cp focus.tsv selection.mk direct.tsv conditional.tsv "$stage/"
    make --no-print-directory -sC "$stage" -f selection.mk lists prefix="$prefix"
    cmp "$manifest" "$stage/lists.sha256"
    grep -Fx "$prefix/wavefront-inputs/c-testsuite/tests/single-exec/00068.c" <(sed -n 4p "$stage/lists/f0-0") >/dev/null
    grep -Fx "$prefix/wavefront-inputs/c-testsuite/tests/single-exec/00181.c" <(sed -n 21p "$stage/lists/f0-1056") >/dev/null
done
mkdir queue records tools
ln -s "$q/build" build
ln -s "$q/build" original/build
mkdir original/raw
cp "$q"/raw/00-f0-{0,1056}.log original/raw/
cp "$r"/{PLAN.md,untraced.sh} .
cp untraced/lists.sha256 .
grep -hE '  t6[sp]/p(0|1056)/buster-cc$' build/{layout,private}.sha256 >four.sha256
cmp four.sha256 "$r/build/four.sha256"
while read -r hash file; do grep -Fxq "$file: OK" "$r/build/four.log"; done <four.sha256
patch -s --fuzz=0 -o pair.c "$q/capture.c" <"$r/pair.patch"
# The controller executable hash belongs to Debian GCC on the build host.
# Verify the frozen source independently of the local replay compiler.
grep -v '  tools/pair$' "$r/checks/freeze.sha256" | sha256sum --quiet -c -
cp "$r/checks/freeze.sha256" .
digest=$(sha256sum freeze.sha256)
expected=0
for b in B0{00..29}; do
    : >"queue/$b.outer"
    mkdir "$b" "records/$b"
    ln -s "$w/records/$b" "$b/raw"
    ln -s "$q/build" "$b/build"
    ln -s "$w/lists.sha256" "$b/lists.sha256"
    receipt="$r/holds/$b.log"
    test "$(wc -l <"$receipt")" = 35
    grep -Fq 'codex-7187-6b38a4c7:' "$receipt"
    grep -Fq 'AMD Ryzen 7 9700X' "$receipt"
    test "$(grep -c '^PSR ' "$receipt")" = 2
    grep -Fxq 'cpu=2 siblings=2 aslr=2 page=4096 stage_bytes=53' "$receipt"
    grep -Fxq 'recorded f0-0 at O0 pad 0, 1288 children' "$receipt"
    grep -Fxq 'recorded f0-1056 at O0 pad 1056, 1624 children' "$receipt"
    grep -Fxq "$digest" "$receipt"
    test "$(tail -1 "$receipt")" = "complete $b"
    echo "complete $b" >>ledger
    for log in 00-f0-0.log 00-f0-1056.log; do
        file=records/$b/$log
        xz -dc "$r/$file.xz" >"$file"
        grep -Fxq "$(sha256sum "$file")" "$receipt"
    done
    expected=$((expected+2912))
done
echo COMPLETE >>ledger
cmp ledger "$r/run.log"
sha256sum --quiet -c "$r/checks/queue.sha256"
bash "$r/build/reader.sh"
"${CC:-cc}" ${CFLAGS:--std=c17 -O2 -Wall -Wextra -Werror} -I. -I"$q" "$r/pairs.c" -lm -o read-pairs
./read-pairs
awk -f "$r/strata.awk" pairs.tsv >strata.tsv
awk -f "$r/audit.awk" pairs.tsv blocks.tsv original/raw/*.log B*/raw/*.log >objects.tsv
for table in pairs blocks ranks summary strata objects; do
    cmp "$table.tsv" "$r/tables/$table.tsv"
done
cat summary.tsv
echo "Checked the archived pair, 30 holds, $expected untraced children, 480 fresh inodes and both votes."
# These exercise the parser after bypassing the outer checksum check.
mkdir saved
mv pairs.tsv ranks.tsv blocks.tsv summary.tsv saved/
target=B000/raw/00-f0-0.log
cp "$target" good
reject() {
    sed -E "$2" good >"$target"
    if cmp -s good "$target"; then echo "unchanged mutation: $1"; exit 1; fi
    mkdir "$1"
    rc=0
    ./read-pairs >"$1/out" 2>"$1/err" || rc=$?
    test "$rc" = 2 && grep -q '^invalid screen: ' "$1/err" || { echo "unexpected result: $1"; exit 1; }
    mv pairs.tsv blocks.tsv ranks.tsv summary.tsv "$1/"
}
reject position '14s/^4\s/5\t/'
reject predecessor '11s/^1\s/2\t/'
reject order '10s/0 0 2/0 0 3/'
reject copy '10s/t6s 0/t6s 2/'
reject inode '3s/ [0-9]+ ([0-9a-f]{64})$/ 151831671 \1/'
reject image '2s/2f64/2f65/'
reject padding 's/stack_bytes=332/stack_bytes=331/'
reject list '1s/47487a/47487b/'
reject count '14s/^4\s[0-9]+/4\t95/'
reject major '14s/\t0\t/\t1\t/'
reject launcher 's/self_majflt=0/self_majflt=1/'
reject truncated '$d'
reject extra '$p'
cp good "$target"
./read-pairs
for t in pairs blocks ranks summary; do cmp "$t.tsv" "saved/$t.tsv"; done
echo 'Rejected 13 stream mutations and reproduced both comparisons after restoration.'
