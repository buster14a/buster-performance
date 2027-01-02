#!/bin/bash
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Based on startup-disputes-7187-2027-01-02/build/four.sh at 41a4c0f669.
# Invoke inside an empty directory on the Debian build host.
set -euo pipefail
export LC_ALL=C SOURCE_DATE_EPOCH=1700000000
unset CPATH C_INCLUDE_PATH CPLUS_INCLUDE_PATH
record=$(realpath "$(dirname "$0")/..")
base=$(dirname "$record")
prior=$base/startup-00162-7187-2027-01-01
helpers=$base/directive-helpers-7187-2027-01-01
order=$base/shared-lexer-readiness-7187-2027-01-01/build/release/cand.order
test -n "$BUSTER" && test -n "$PACKAGES"
(cd "$prior" && sha256sum --quiet -c SHA256SUMS)
make -sf "$helpers/build/unpack.mk" PACKAGES="$PACKAGES" unpack
opts=(SYSROOT="$PWD/sysroot" BUSTER="$BUSTER" 'pads=1056 1584 3168 3696')
recipe=$helpers/build/sysroot.mk
make -sf "$recipe" "${opts[@]}" prepared
make -sf "$recipe" "${opts[@]}" -o all trial.prepared
# The historic rules reuse cc.o and optimizer.o from the same phase mod 64.
make -sf "$recipe" -j2 "${opts[@]}" -o all t4s/p3696/buster-cc t5s/p3168/buster-cc t5s/p3696/{cc,optimizer}.o
mkdir t7s
patch -s --fuzz=0 -o t7s/order "$order" < "$prior/build/cand.patch"
grep '  t7s/order$' "$prior/build/orders.sha256" | sha256sum -c -
make -sf "$prior/build/relink.mk" "${opts[@]}" t7s/p{3168,3696}/buster-cc
test "$(find . -type f -name buster-cc | wc -l)" = 4
sha256sum -c "$record/pins/images.sha256"
