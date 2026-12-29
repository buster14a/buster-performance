#!/usr/bin/env bash
# Own a temporary directory, never write to either source tree.
set -euo pipefail
export LC_ALL=C
here=$PWD
scratch=$(mktemp -d "$(git rev-parse --absolute-git-dir)/q10.XXXXXXXX")
trap 'rm -rf -- "$scratch"' EXIT
mode=$1
bash prepare.sh "$scratch"
cd "$scratch"
mkdir tables
cp inputs.tsv excluded.tsv tables/
if [[ $mode == oracle ]]; then
    revision=a5e5817d5ff2d76a9797c1b4e38c3a3ef91f8556
    git -C "$BUSTER" archive "$revision" -- src/buster/tools/dev src/buster/tools/ci/suite_hash.h src/buster/compiler/opt/cli_objrecord.h | tar -xf -
    "$CC" -O2 -Isrc/buster/tools/dev "$here/oracle.c" -lm -o oracle
    cut -f2 inputs.tsv | xargs ./oracle | sort > reference
    # Compare each result with the independent reader.
fi
flags=(-std=c17 -Wall -Wextra -Werror -O3)
if [[ $mode == sanitize ]]; then
    flags+=(-O1 -fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer -no-pie)
fi
"$CC" "${flags[@]}" "$here/study.c" -lm -o study
./study
cmp <(cut -f1-14,16 tables/holds.tsv) <(cut -f1-14,16 tables/current.tsv)
if [[ $mode == oracle ]]; then
    sort recomputed > observed
    cmp observed reference
    echo "$(wc -l < reference) pinned production ratios and round counts agree to ten decimal places"
fi
cp recomputed recomputed.before
diff -qr "$here/tables" tables
# Reject a repeated binary and an absent deciding retest in isolated copies.
read -r _ dir _ < inputs.tsv
cp "$dir/manifest" saved
awk 'NR==3 {h=$1} NR==4 {$1=h} {print}' saved > "$dir/manifest"
if ./study > /dev/null 2> error; then exit 1; fi
grep -q 'stationary binary' error
cp saved "$dir/manifest"
read -r id name _ < <(grep -m1 -- '-again ' recomputed.before)
dir=$(awk -v id="$id" 'index($1,id)==1 {print $2}' inputs.tsv)
mv "$dir/raw/$name.raw" cut
if ./study > /dev/null 2> error; then exit 1; fi
grep -q "$name.raw" error
echo "Replay, fixtures, known distributions, size of search and frozen tables agree ($mode)"
