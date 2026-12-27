#!/bin/bash
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# On the build machine, where a fresh anonymous pipe has 4 KiB pages.
set -euo pipefail
test "$(getconf PAGESIZE)" = 4096
clang -O2 -Wall -Wextra -Werror "$REC/piece.c" -o "$RUN/bin/piece"
dir=$(mktemp -d "$RUN/io.XXXXXX")
cd "$dir"
printf '%s\n' '#define PRELUDE 1' >pre.h
printf 'arm\tpath\tbytes\ttrailer\tforced\twriter\texit\tobject\tdep\tfirst\tlast\n'
for size in 0 8191 8192 8193 65537; do
    for trailer in valid error; do
        if [[ $size = 0 && $trailer = error ]]; then continue; fi
        for forced in no yes; do
            extra=()
            if [[ $forced = yes ]]; then extra=(-include pre.h); fi
            for kind in file fifo; do
                if [[ $kind = file ]]; then
                    "$RUN/bin/piece" "$size" "$trailer" file >piece.c
                else
                    mkfifo piece.c
                fi
                for arm in od of cd cf clang; do
                    compiler=$RUN/pads/$arm-0
                    if [[ $arm = clang ]]; then compiler=$arm; fi
                    echo stale >sample.o
                    echo stale >sample.d
                    writer=0
                    if [[ $kind = fifo ]]; then
                        timeout 8 "$RUN/bin/piece" "$size" "$trailer" fifo >piece.c &
                        child=$!
                    fi
                    rc=0
                    timeout 8 "$compiler" -MD -MF sample.d "${extra[@]}" -c piece.c -o sample.o 2>log || rc=$?
                    if [[ $kind = fifo ]]; then wait "$child" || writer=$?; fi
                    test "$writer" -le 1
                    test "$rc" -le 1
                    object=none
                    dep=none
                    first=0
                    last=0
                    if [[ -f sample.o ]]; then
                        object=stale
                        if nm --defined-only sample.o >symbols 2>/dev/null; then
                            object=elf
                            first=$(grep -c ' first$' symbols || true)
                            last=$(grep -c ' last$' symbols || true)
                        fi
                    fi
                    if [[ -f sample.d ]]; then
                        dep=stale
                        if grep -q 'piece.c' sample.d; then dep=written; fi
                    fi
                    if [[ $arm = od ]]; then
                        cp log want.log
                        if [[ -f sample.o ]]; then cp sample.o want.o; fi
                        if [[ -f sample.d ]]; then cp sample.d want.d; fi
                        expected="$rc $object $dep $first $last"
                    elif [[ $arm != clang ]]; then
                        test "$rc $object $dep $first $last" = "$expected"
                        cmp log want.log
                        if [[ -f sample.o ]]; then cmp sample.o want.o; fi
                        if [[ -f sample.d ]]; then cmp sample.d want.d; fi
                    fi
                    printf '%s\t%s\t%s\t%s\t%s\t%s\t%s\t%s\t%s\t%s\t%s\n' "$arm" "$kind" "$size" "$trailer" "$forced" "$writer" "$rc" "$object" "$dep" "$first" "$last"
                done
                unlink piece.c
            done
        done
    done
done
