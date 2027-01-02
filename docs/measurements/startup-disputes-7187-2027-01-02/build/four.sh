#!/bin/bash
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Use only the four individual image rules at f9debacd24. Run from an empty directory.
set -euo pipefail
export LC_ALL=C SOURCE_DATE_EPOCH=1700000000
unset CPATH C_INCLUDE_PATH CPLUS_INCLUDE_PATH
root=$(realpath "$(dirname "$0")"/../..)
q=$root/relink-qualification-7187-2027-01-01
h=$root/directive-helpers-7187-2027-01-01
test -n "$BUSTER" && test -n "$PACKAGES"
(cd "$q" && sha256sum --quiet -c SHA256SUMS)
make -sf "$h/build/unpack.mk" PACKAGES="$PACKAGES" unpack
opts=(SYSROOT="$PWD/sysroot" BUSTER="$BUSTER" 'pads=0 1056')
make -sf "$h/build/sysroot.mk" "${opts[@]}" prepared
# The historical 'all' target makes other programs. Omit it and request only objects.
make -sf "$h/build/sysroot.mk" "${opts[@]}" -o all trial.prepared
make -sj2 -f "$h/build/sysroot.mk" "${opts[@]}" -o all \
    t4s/p{0,1056}/pad.o t5s/p{0,1056}/{cc,optimizer}.o t4p/p{0,1056}/optimizer.o
mkdir t6s t6p
make -sC t6p -f "$q/build/order.mk" orders | cmp - "$q/build/order.log"
cmp t6p/pair.patch "$q/build/pair.patch"
cp t6p/cand t6s/order
grep -E '  t6[sp]/p(0|1056)/buster-cc$' "$q"/build/{layout,private}.sha256 -h >four.sha256
test "$(wc -l <four.sha256)" = 4
make -sf "$q/build/private.mk" "${opts[@]}" t6{s,p}/p{0,1056}/buster-cc
test "$(find . -type f -name buster-cc | wc -l)" = 4
sha256sum -c four.sha256
