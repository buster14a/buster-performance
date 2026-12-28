#!/bin/bash
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
# Reconstruct the four trial merges against precisely these input revisions.
# Run in a buster checkout with the listed commits. All writes use a private Git index.
set -eu -o pipefail
export LC_ALL=C
trial_dir=$(mktemp -d)
export GIT_INDEX_FILE="$trial_dir/index"
base=0800396d67240272638ae0c0e5b7d95c96e309ba
head=214e4f725e7b9532b7b05caefb4d1026b072fa18
kw=f1c4238c375de7fc6715e566dac00c483a27d99e

record_tree() {
    local actual
    actual=$(git write-tree)
    test "$actual" = "$2" || { echo "unexpected $1 tree $actual" >&2; exit 1; }
    printf '%s\t%s\n' "$1" "$actual"
}

# Pair each independent change with the parent and the candidate. Keep the
# neighbor's declarator interfaces except for the removed lazy depth flag.
single() {
    local name=$1 ref=$2 parent=$3 candidate=$4 bad file
    git merge-tree --write-tree "$base" "$ref" >"$trial_dir/parent"
    git read-tree "$(head -1 "$trial_dir/parent")"
    record_tree "$name-parent" "$parent"
    git merge-tree --write-tree "$head" "$ref" >"$trial_dir/conflicts" || test $? = 1
    bad=$(head -1 "$trial_dir/conflicts")
    git read-tree "$bad"
    for file in $(awk '/^100644 .* 1\t/{print $4}' "$trial_dir/conflicts"); do
        if [[ $file == */lower_c17.c ]]; then
            # T2 and this change each remove the need for the old saved_code.
            git show "$bad:$file" | sed '/^<<<<<<</,/^>>>>>>>/d' >"$trial_dir/resolved"
        else
            git show "$bad:$file" | sed -e '/^<<<<<<</,/^=======/d' -e '/^>>>>>>>/d' \
                -e '/wf_b1d_ensure_structured/d' -e 's/, bool\* io_structured//g' \
                -e 's/, io_structured//g' -e 's/, \&sink->structured//g' >"$trial_dir/resolved"
        fi
        git update-index --add --cacheinfo "100644,$(git hash-object -w "$trial_dir/resolved"),$file"
    done
    record_tree "$name-candidate" "$candidate"
    git diff --check "$parent" "$candidate"
}

single add6656 7a0b63d019104143bea5bb05889049f5aee7f638 \
    31b3fc514d3745ea427bcd640fa90433f69fe52f e6e2040e049d065808b2adc089f8ff8fab0b94ce
single add6694 2c0228d682dc1cdcae5eba851e2107abaedf6bb6 \
    e537411e6f2f463fa8163dd6ce7a947bb82b8342 befbd131b769951c5e7553c74416bcc890664ede
single add6696 9748f1792d4f4af20e28d2dd9b702615a56df6be \
    92d4203be052de446cd0540863e8b8d62ded4f2b 0a0b8f1f14c0f6bc02857c9ac94e9690e2c460e4

# Combine T4, string pooling and operator checks. Keep the result as a tree
# before applying the keyword-specific part of the address-taking change.
git read-tree "$base"
for ref in 061352c98439483e44a19bdb08b5740d8a6b2689 \
           af478767083ef960ba4c50d5b6abdcdc97b8982e \
           8e266840767d87335535c4681b4e484bd21ea4f3; do
    git diff --binary "$(git merge-base "$ref" "$base")" "$ref" | git apply --3way --cached
done
prior=$(git write-tree)
git diff --binary "$kw^" "$kw" | git apply --3way --cached
record_tree mix6-parent 2972fb9f1cd0f3da733ddd597a7397bb7de6db48

git read-tree "$prior"
git diff --binary "$base" "$head" | git apply --3way --cached || test "$(git ls-files -u|wc -l)" = 6
for file in src/buster/compiler/engine.h src/buster/tools/ci/modules.txt; do
    for i in 1 2 3; do git show ":$i:$file" > "$trial_dir/$i"; done
    git merge-file -p "$trial_dir"/{2,1,3} > "$trial_dir/conflict" || test $? = 1
    if [[ $file == */engine.h ]]; then
        sed '/^<<<<<<<\|^=======\|^>>>>>>>/d' "$trial_dir/conflict" > "$trial_dir/resolved"
    else
        sed -e '/^<<<<<<</d' -e '/^=======/,/^>>>>>>>/d' \
            -e 's@src/buster/compiler/lower_walk_body.c @src/buster/compiler/lower_walk_body.c src/buster/compiler/lower_jumps.c @' \
            "$trial_dir/conflict" > "$trial_dir/resolved"
    fi
    git update-index --add --cacheinfo "100644,$(git hash-object -w "$trial_dir/resolved"),$file"
done
test "$(git write-tree)" = "76d5123b81adea46302644d868e6b8214d689e86"

# Add the same tests and address scanner. Apply the keyword mask to the
# shared full/tail paths instead of changing the old B1-only loop.
file=src/buster/compiler/lower.c
git diff --binary "$kw^" "$kw" -- . ":(exclude)$file" ':(exclude)src/buster/compiler/opt/b1_sink.c' | git apply --3way --cached
git diff "$kw^" "$kw" -- "$file" | awk 'NR<=4 && !/^index / { print; next } /^@@ / { on = /wf_scan_addr_taken_cold/ } on' | git apply --cached
git show ":$file" | awk '
    { sub(/m_id \| \(uint64_t\)mp_l/, "m_id | m_word | (uint64_t)mp_l"); print }
    /const uint64_t m_id = / {
        match($0, /^ +/)
        print substr($0, 1, RLENGTH) "const uint64_t m_word = (uint64_t)_mm512_cmpge_epu8_mask(vk, _mm512_set1_epi8(WF_TOK_KW_BASE));"
    }' > "$trial_dir/lower.c"
git update-index --add --cacheinfo "100644,$(git hash-object -w "$trial_dir/lower.c"),$file"
record_tree mix6-candidate 0bcb4f26cd9c89f4486750d1482bfbb58b5f8e45
git diff --check 2972fb9f1cd0f3da733ddd597a7397bb7de6db48 0bcb4f26cd9c89f4486750d1482bfbb58b5f8e45
