#!/usr/bin/env bash
# Called by rebuild.sh inside its private directory. Mutate copies of the
# original virtual-clock trial, never the originals or an archived receipt.
set -euo pipefail
readers=(prior/read-base prior/read-buster-6528 ./read-current)
check_report() {
    local expected=$1 status tool suffix
    for tool in "${readers[@]}"; do
        status=0
        : >"test-data/${tool##*/}.tsv"
        "$tool" test-data "test-data/${tool##*/}.tsv" >"test-data/${tool##*/}.out" || status=$?
        test "$status" = "$expected"
        awk -v rc="$expected" 'END {exit !($1=="manifest" && NF==14 && $7==rc)}' "test-data/${tool##*/}.tsv"
        for suffix in out tsv; do
            cmp "test-data/read-base.$suffix" "test-data/${tool##*/}.$suffix"
        done
    done
}
mkdir test-data
cp -R prior/trials/changed/on/{manifest,machine,raw} test-data
again=raw/p3696-sqlite3-again.raw
first=raw/p3696-sqlite3.raw
check_report 0
cp test-data/read-current.out full
cp test-data/read-current.tsv accepted
mv "test-data/$again" retest
check_report 3
grep -q 'next is p3696-sqlite3-again' test-data/read-current.out
for change in '$d' '$s/rounds=25/rounds=23/' '$s/copies=4/copies=2/' '$s/sweep=./sweep=f/' \
    '$s/cell=p3696/cell=p3168/' '3p' '3d' '3s/slot=0/slot=1/' '3s/state=other/state=self/' \
    '3s/copy=0/copy=1/' '3s/wall_ns=[0-9]*/wall_ns=0/' '$p'; do
    sed "$change" retest >"test-data/$again"
    check_report 3
done
# A syntactically matching 23-round repeat is still incomplete.
sed -e '/^sample round=2[45] /d' -e '$s/rounds=25/rounds=23/' retest >"test-data/$again"
check_report 3
cp retest "test-data/$again"
check_report 0
cmp full test-data/read-current.out
cmp accepted test-data/read-current.tsv
# No crossing an exact manifest boundary, even with all the right files.
cp test-data/manifest saved
sed '1s/0002$/0003/' saved >test-data/manifest
check_report 3
cp saved test-data/manifest
# The difference between within and over is the reader's unrounded ratio.
# All first-pass copies for this particular cell have 25 measured rounds.
cp "test-data/$first" original
mv "test-data/$again" saved-again
for ratio in 1010000 1010001; do
    sed -e '/^sample .*label=main/s/wall_ns=[0-9]*/wall_ns=1000000/' \
        -e "/^sample .*label=head/s/wall_ns=[0-9]*/wall_ns=$ratio/" original >"test-data/$first"
    if [[ $ratio == 1010000 ]]; then
        check_report 0
    else
        check_report 3
    fi
done
# Complete raw prefixes with a recomputable stable ratio. Only the six
# permitted checkpoints pass below 25, even with exact receipt counts.
for n in 12 13 14 15 17 19 21 23 24; do
    awk -v n="$n" '
        $1=="sample" {
            split($2, r, "=")
            if (r[2] > n) next
            sub("wall_ns=[0-9]+", "wall_ns=1000000")
        }
        $1=="complete" {sub("rounds=25", "rounds=" n)}
        {print}' original >"test-data/$first"
    if (( n % 2 )); then
        check_report 0
    else
        check_report 3
    fi
done
cp original "test-data/$first"
# A valid full repeat replaces its own first-pass ratio. Even a tiny
# unrounded excess on one pad controls the verdict.
for ratio in 1010000 1010001; do
    sed -e '/^sample .*label=main/s/wall_ns=[0-9]*/wall_ns=1000000/' \
        -e "/^sample .*label=head/s/wall_ns=[0-9]*/wall_ns=$ratio/" saved-again >"test-data/$again"
    check_report "$((ratio - 1010000))"
done
cp "prior/trials/over/on/$again" "test-data/$again"
check_report 1
# No exemption from the mandatory full pass because a later ratio is over.
mv test-data/raw/p0-shell.raw short
check_report 3
sed '/^sample .*label=head/s/wall_ns=[0-9]*/wall_ns=900000000/' short >test-data/raw/p0-shell.raw
check_report 3
cp short test-data/raw/p0-shell.raw
check_report 1
echo 'Missing, mismatched and malformed receipts, exact 1%, retests and restored sets agree'
