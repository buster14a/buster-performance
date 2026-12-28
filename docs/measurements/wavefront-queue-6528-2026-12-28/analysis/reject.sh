#!/usr/bin/env bash
# Called from the record directory. Each change must fail closed even
# without the input checksums. Compare with the checked-in originals.
set -euo pipefail
out=$1
root=$PWD
mkdir -p "$out/bad/inputs"
cd "$out/bad"
cp "$root"/inputs/{profiles,audit,retirement}.tsv inputs/
reject_change() {
    local file="inputs/$1.tsv" status=0
    awk -F '\t' -v OFS='\t' "$2" "$root/$file" >"$file"
    ! cmp -s "$root/$file" "$file" || exit 1
    "$out/test" >"$1.out" 2>"$1.err" || status=$?
    test "$status" = 2
    grep -q ' row ' "$1.err"
    cp "$root/$file" "$file"
}
reject_change audit 'NR==2 {id=$1} NR==3 {$1=id} {print}'
reject_change audit 'NR==2 {$5=3} {print}'
reject_change audit 'NR==2 {$13=1} {print}'
reject_change profiles 'NR==1 {$1="ffffffffffffffff"} {print}'
reject_change profiles 'NR==1 {$5=1-$5} {print}'
reject_change profiles 'NR==1 {$6=2} {print}'
reject_change profiles 'NR==1 {$12=$11} {print}'
reject_change profiles 'NR==1 {$10=1} {print}'
reject_change profiles 'NR==1 {$8="120000000001"} {print}'
reject_change profiles 'NR==1 {$8="99999999999999999999"} {print}'
reject_change profiles 'NR==1 {print} {print}'
reject_change profiles 'NR==204 {next} {print}'
reject_change retirement 'NR==2 {$1="10000000000000000"} {print}'
echo '13 malformed, truncated or mismatched inputs rejected'
