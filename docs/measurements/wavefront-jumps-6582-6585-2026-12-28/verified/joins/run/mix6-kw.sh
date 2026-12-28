#!/bin/bash
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
set -eu -o pipefail; cd "$J";mkdir -p mix6-check;cd mix6-check
src=../mix6-candidate-src/src/samples/compiler/values
clang -std=gnu17 -O0 -c "$src/pointee_addr_main.c" -o main.o
clang -std=gnu17 -w -O0 -c "$src/pointee_addr.c" -o ref.o
clang main.o ref.o -o ref;timeout 10 ./ref >ref.txt
printf 'n\tdriver\tobject_sha256\tresults_sha256\treports\n' >out.tsv
pad=""
for ((k=0;k<64;++k));do
  sed '/^int pa_word_\|^double pa_word_/{n;s/^{/{'"$pad"'/;}' "$src/pointee_addr.c" >kw.c
  for d in cc opt; do
    args=(); if [[ $d = opt ]]; then args=(--wf-opt -O2 --opt-verify --opt-report);fi
    for v in mix6-parent mix6-candidate;do
      timeout 14 "../$v/buster-$d" -std=gnu17 -w "${args[@]}" -c kw.c -o "$v.o" >"$v.log" 2>&1 || { tail -5 "$v.log";exit 1; }
      clang main.o "$v.o" -o exe; timeout 12 ./exe > "$v.txt";cmp "$v.txt" ref.txt
    done
    cmp mix6-{parent,candidate}.o;cmp mix6-{parent,candidate}.log
    printf '%d\t%s\t%s\t%s\t%d\n' "$k" "$d" "$(sha256sum mix6-candidate.o|cut -c1-64)" "$(sha256sum ref.txt|cut -c1-64)" "$(wc -l <mix6-parent.log)" >>out.tsv
  done
  pad="$pad;"
done
test "$(wc -l < out.tsv)" = 129;tail -1 ref.txt;sha256sum out.tsv
