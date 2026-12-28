#!/bin/bash
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
set -eu
out=$1
shift
mkdir -p "$out"
mapfile -d '' -t arch < <(BUSTER_HOST_ARCH=vector ./build.sh print-host-flags)
test "${#arch[@]}" -gt 3
for driver in "$@"; do
  read -ra cc_flags <<<"$(sed -n "s/^buster-$driver compile //p" src/buster/app/drivers.flags)"
  read -ra ld_flags <<<"$(sed -n "s/^buster-$driver link //p" src/buster/app/drivers.flags)"
  file=src/buster/app/$driver.c
  if [[ $driver == wf ]]; then file=src/tests/compiler/driver.c; fi
  clang "${arch[@]}" "${cc_flags[@]}" -Isrc "$file" "${ld_flags[@]}" -o "$out/buster-$driver" &
  pids+=("$!")
done
for pid in "${pids[@]}"; do wait "$pid"; done
sha256sum "$out"/buster-*
