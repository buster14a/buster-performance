#!/bin/bash
set -euo pipefail
out=$(realpath -m "$1")
repo=$(realpath "$2")
mkdir -p "$out/pkg/bin" "$out/pkg/include" "$out/project" "$out/override"
cp "$BUSTER" "$out/pkg/bin/buster-opt"
cp "$repo/include/spmd.h" "$out/pkg/include/"
cp "$repo/src/samples/compiler/opt/spmd/header.c" "$out/project/"
cd "$out/project"
ln -s "$out/pkg/bin/buster-opt" driver
for level in O0 O2; do
    ./driver "-$level" -march=x86-64-v4 --opt-verify --spmd-report -c header.c -o header.o 2>"$level.log"
    test "$(grep -c ' lanes$' "$level.log")" = 4
    clang -no-pie header.o -o header
    ./header
    echo "$level installed via symlink PASS"
    cat "$level.log"
done
printf '#define BUSTER_TEST_OVERRIDE 1\n' >../override/spmd.h
cat >priority.c <<'EOF'
#include <spmd.h>
#ifndef BUSTER_TEST_OVERRIDE
#error wanted override
#endif
int via_override(void) { return __SPMD_C__; }
EOF
for flag in -I -isystem; do
    ./driver "$flag" ../override -c priority.c -o override.o
    echo "$flag override PASS"
done
rc=0
./driver -nostdinc -c header.c -o missing.o >missing.log 2>&1 || rc=$?
test "$rc" = 1
grep -F "'spmd.h' file not found" missing.log
./driver -nostdinc -I ../override -c priority.c -o explicit.o
echo '-nostdinc implicit refused, explicit accepted PASS'
