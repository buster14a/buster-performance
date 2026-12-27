#!/bin/bash
# Mutate the implementation, not just the answer key. All builds are untimed.
set -euo pipefail
src=$PWD
cd "$1"
: "${CC:=clang-23}"
expect_failure()
{
    local message=$1
    shift
    if "$@" >diagnostic 2>&1 || ! grep -Fq "$message" diagnostic; then
        cat diagnostic
        echo "missing diagnostic for $*" >&2
        exit 1
    fi
    echo "$message caught by $*"
}
./resolve check fixtures
./audit fixtures.ref fixtures.got | grep -Fx 'total=22 answered=22 skipped=0'
for fault in deduction conversion ranking; do
    case "$fault" in
        deduction) expr='s/\*slot = value;/\*slot = value | Const;/' ;;
        conversion) expr='s/src->kind <= SmallInt \&\& dst->kind == Int)/src->kind <= SmallInt \&\& dst->kind == Integer)/' ;;
        ranking) expr='s/!\(.*d\[a\].flags \& Template)\) \&\& (d\[b\].flags \& Template)/\1 \&\& !(d[b].flags \& Template)/' ;;
    esac
    sed "$expr" "$src/resolve.c" > "$fault.c"
    "$CC" -std=gnu17 -Wall -Wextra -Werror -O2 -I"$src" "$fault.c" -o "$fault"
    expect_failure 'wrong answers' "./$fault" check fixtures
    head -2 diagnostic
    if [[ $fault != deduction ]]; then
        expect_failure 'chosen declaration mismatch' ./audit fixtures.ref fixtures.got
    fi
done
./resolve check fixtures
head -n -1 fixtures.got > short.tsv
expect_failure 'row 22' ./audit fixtures.ref short.tsv
sed '2s/^2/1/' fixtures.got > duplicate.tsv
expect_failure 'row 2' ./audit fixtures.ref duplicate.tsv
sed '1s/ok/bad/' fixtures.got > inconsistent.tsv
expect_failure 'row 1' ./audit fixtures.ref inconsistent.tsv
awk '{print $1 "\t0\tunknown"}' fixtures.got > empty.tsv
expect_failure 'no answered calls' ./audit fixtures.ref empty.tsv
for unit in containers regex ranges llvm json; do
    awk 'BEGIN{OFS=FS="\t"} !changed && $3=="ok" { $2+=1;changed=1 } {print}' "$unit.got" > planted.tsv
    expect_failure 'chosen declaration mismatch' ./audit "$unit.ref" planted.tsv
done
sha256sum --quiet -c oracle.sha256
sha256sum --quiet -c checked.sha256
