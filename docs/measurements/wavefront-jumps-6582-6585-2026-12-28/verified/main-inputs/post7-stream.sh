#!/bin/bash
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
# Use C17 trigraphs for the delimiters. Exercise a pipe and a regular file
# at the same relative input name, with a long macro just before a jump.
set -eu -o pipefail; cd "$J"; export LC_ALL=C
out=$(mktemp -d "$J/post7-stream-XXXXXX"); echo "$out" >&2; cd "$out"
cat >ok.c <<'EOF'
int main(void)
??<
    int trips = 3, total = 0;
    int *p = 0;
again:;
    int a??(2??) = ??< p ? p??(1??) + 1 : 2, 7 ??>;
    p = a;
    total = 10 * total + p??(0??);
    FILL
    if (--trips) goto again;
    return total != 288;
??>
EOF
cat >enter.c <<'EOF'
int enter(int n)
??<
    FILL
    goto L;
    int a??(n??);
L:
    return n;
??>
EOF
for n in 4095 4096 4097 65535; do
  fill=$(printf "%0*d" "$n" 0 | tr 0 ';')
  clang -w -O2 -std=c17 "-DFILL=$fill" ok.c -o clang-ref; timeout 12 ./clang-ref
  for d in cc opt; do
    flags=(-w -std=c17 "-DFILL=$fill" -c)
    if [[ $d == opt ]];then flags+=(--wf-opt -O2 --opt-report --opt-verify);fi
    for src in ok enter; do
      for mode in file pipe;do
        for arm in parent candidate; do
          dir="$n-$d-$src-$mode-$arm";mkdir "$dir"
          (
            cd "$dir"
            if [[ "$mode" == pipe ]];then
              mkfifo test.c
              timeout 12 bash -c 'cat "$1" >test.c' feed "../$src.c" & writer=$!
            else
              cp "../$src.c" test.c
            fi
            rc=0
            timeout 12 "$J/post7-$arm/buster-$d" "${flags[@]}" test.c -o test.o >log 2>&1 || rc=$?
            if [[ "$mode" == pipe ]]; then wait "$writer"; fi
            if [[ $src == enter ]]; then
              test "$rc" = 1; test ! -f test.o
              grep -q 'a jump into the scope of a variably modified declaration' log
            else
              test "$rc" = 0 || { tail -5 log >&2;exit 1; }
              clang test.o -o test; timeout 10 ./test
            fi
          )
          cmp "$n-$d-$src-file-parent/log" "$dir/log"
          if [[ $src == ok ]];then cmp "$n-$d-$src-file-parent/test.o" "$dir/test.o"; fi
        done
      done
      (
        cd "$n-$d-$src-file-parent"
        printf '%d\t%s\t%s\t' "$n" "$d" "$src"
        if [[ $src == ok ]];then sha256sum test.o;else sha256sum log;fi
      )
    done
  done
done
