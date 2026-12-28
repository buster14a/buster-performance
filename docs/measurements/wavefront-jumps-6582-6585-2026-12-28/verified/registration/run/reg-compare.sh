#!/bin/bash
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
set -eu -o pipefail
export LC_ALL=C
old=214e4f725e7b9532b7b05caefb4d1026b072fa18
head=40c6434634ff8c741930a237330bf9f2edb9ed0e
base=0800396d67240272638ae0c0e5b7d95c96e309ba
test "$(git merge-base "$old" "$head")" = "$old"
test "$(git merge-base "$head" 9662e1a3854b6c28327e29301f1289c4462b1479)" = "$base"
file=src/buster/tools/ci/modules.txt
test "$(git diff --name-only "$old" "$head")" = "$file"
cmp <(git show "$old:$file" | tr -s '[:space:]' '\n' | sort) <(git show "$head:$file" | tr -s '[:space:]' '\n' | sort)
printf 'driver\tpath\tmeasured_sha256\tcurrent_sha256\n'
for d in cc opt; do
  before="$J/sweep-$d-${old:0:10}"
  after="$J/sweep-$d-${head:0:10}-proof"
  cmp <(sed "1s/$old\$/$head/" "$before/manifest") "$after/manifest"
  for dir in "$before" "$after"; do
    (cd "$dir"
     { sha256sum wf_bench base/*/buster-cc head/*/buster-cc
       find -L wavefront-inputs -name .git -prune -o -type f -print0 | sort -z | xargs -0 sha256sum | sha256sum | sed 's/-$/wavefront-inputs/'
     } | cmp - <(tail -n +2 manifest))
  done
  test "$(wc -l < "$after/manifest")" = 19
  test "$(awk 'NR>1 && $2 ~ /^(head|base)\/p[0-9]+\/buster-cc$/ {print $2}' "$before/manifest" |sort -u |wc -l)" = 16
  for arm in base head; do
    for p in 0 528 1056 1584 2112 2640 3168 3696;do
      test -x "$after/$arm/p$p/buster-cc"
    done
  done
  while read -r hash path; do
    if [[ $path = wavefront-inputs ]]; then
      printf '%s\t%s\t%s\t%s\n' "$d" "$path" "$hash" "$hash"
      continue
    fi
    cmp "$before/$path" "$after/$path"
    oldhash=$(sha256sum "$before/$path" |cut -d' ' -f1)
    newhash=$(sha256sum "$after/$path" |cut -d' ' -f1)
    test "$hash" = "$oldhash";test "$hash" = "$newhash"
    printf '%s\t%s\t%s\t%s\n' "$d" "$path" "$oldhash" "$newhash"
  done < <(tail -n +2 "$before/manifest")
done
