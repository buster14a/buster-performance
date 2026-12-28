#!/bin/bash
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
set -eu -o pipefail
: "${J:?set J to a new absolute scratch directory}"
: "${RECORD:?set RECORD to this registration directory}"
export BUSTER_HOST_ARCH=vector LC_ALL=C J
root=$PWD
mkdir -p "$J"; cp "$RECORD"/run/* "$J/"
cp "$RECORD"/../joins/run/{drivers,joins-control,joins-structure,joins-values}.sh "$J/"
cp "$RECORD"/../review/review-{main,select,multi,edited}.c "$J/"
cp -r "$RECORD/../focused" "$J/"
cp "$RECORD/../updated/work/structgen.c" "$J/"
mkdir "$J/review4-out"
cp "$RECORD"/../updated/review/{fallbacks,clang-0}.txt "$J/review4-out/"
clang -std=gnu17 -O0 -c "$J/review-main.c" -o "$J/review4-out/caller.o"
head=40c6434634ff8c741930a237330bf9f2edb9ed0e
for name in reg9 reg10; do
    case "$name" in
      reg9) parent=9662e1a3854b6c28327e29301f1289c4462b1479;;
      reg10) parent=73bf657fabbad95140e7947370963ee8d99c6429;;
    esac
    candidate=$(git -C "$root" merge-tree --write-tree "$head" "$parent")
    for role in parent candidate; do
        g="$name-$role"
        mkdir "$J/$g-src" "$J/$g"
        git -C "$root" archive "${!role}" | tar -xf - -C "$J/$g-src"
        git -C "$root" ls-tree -rz --name-only "${!role}" > "$J/$g.names"
        cd "$J/$g-src"
        if [[ $role = parent ]]; then
            bash "$J/drivers.sh" "$J/$g" cc opt
        else
            bash "$J/drivers.sh" "$J/$g" cc opt wf
            clang -std=c17 -O2 -Wall -Wextra -Werror src/tests/compiler/gates.c -o "$J/$g/wf_gates"
            "$J/$g/buster-wf" --test > "$J/$name-wf.log" 2>&1
            "$J/$g/wf_gates" --fixture errors "$J/$g/buster-cc" clang "$J/$g/buster-opt" > "$J/$name-errors.log" 2>&1
        fi
    done
    cd "$J"; bash "$name-check.sh"
done
bash reg9-atomic.sh > reg9-atomic.tsv
bash reg10-combo.sh > reg10-combo.tsv
cd "$root"
bash "$J/reg-blobs.sh" > "$J/reg-blobs.tsv"
bash "$J/reg-hashes.sh" > "$J/reg-hashes.tsv"
cd "$J"
sha256sum -c "$RECORD/sha256.txt"
