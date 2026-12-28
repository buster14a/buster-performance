#!/bin/bash
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
set -eu -o pipefail
export LC_ALL=C
build=$1
group=$2
option=${3:-default}
out="$PWD/diag/$build-$group-$option"
mkdir -p "$out"
flags=()
if [[ $option != default ]]; then flags=(--tile-target "$option"); fi
for drv in cc opt; do
  opt=()
  if [[ $drv == opt ]]; then opt=(--wf-opt -O2); fi
  for source in "$group"/*.c; do
    test -f "$source" || continue
    short=${source##*/}
    obs="$out/${short%.c}-$drv"
    for version in post7-parent "$build"; do
        rc=0
        timeout 12 "$version/buster-$drv" -std=gnu17 -w "${opt[@]}" "${flags[@]}" -c "$source" -o "$obs-$version.o" >"$obs-$version.log" 2>&1 || rc=$?
        if ((rc>1)); then echo 'FAIL/crash' "$rc" "$source" "$drv" "$version"; exit 1; fi
        if [[ $version == post7-parent ]]; then prev=$rc; fi
    done
    if [[ $rc != "$prev" ]] || ! cmp -s "$obs-post7-parent.log" "$obs-$build.log"; then
        echo 'FAIL/diagnostic' "$prev" "$rc" "$drv" "$source"
        diff -u "$obs-post7-parent.log" "$obs-$build.log" || :
    elif [[ $rc == 0 ]]; then
        if ! cmp -s "$obs-post7-parent.o" "$obs-$build.o"; then echo 'FAIL/object' "$drv" "$source"; fi
        if [[ $short == neg* || ( $short == ccneg* && $drv == cc ) ]]; then echo 'FAIL/accepted' "$drv" "$source"; fi
        if [[ $short == pos* || $short == run* ]]; then
            gcc "$obs-$build.o" -o "$obs.exe"
            if ! timeout 7 "$obs.exe"; then echo 'FAIL/runtime' "$drv" "$source"; fi
            echo "run $drv $source"
        else
            echo "accept $drv $source"
        fi
    else
        if [[ $short == pos* || $short == run* || $short == ok* || ( $short == ccneg* && $drv == opt ) ]]; then echo 'FAIL/rejected' "$drv" "$source"; fi
        echo "error $drv $source $(cat "$obs-$build.log")"
    fi
  done
done
