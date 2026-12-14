#!/usr/bin/env bash
# Addresses of the functions under the wf_kernels.c padding scheme and under a padding object
# linked first, with GNU ld and lld. Usage: ./run.sh > addresses.txt
set -euo pipefail
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
clang --version | head -1
ld --version | head -1
ld.lld --version | head -1
show() { nm "$1" | grep -E ' (wfk_pass_a|wfk_pass_b|main|wfk_text_pad|first_text_pad)$' | sort -k3 | tr '\n' ' '; echo; }
for linker in bfd lld; do
  for pad in 0 1024 2048; do
    clang -O3 -DWFK_PAD_BYTES=$pad -fuse-ld=$linker -o "$tmp/named" pad.c
    printf 'pad in a named text section, %s, %4d: ' $linker $pad; show "$tmp/named"
  done
  for pad in 0 1024 2048; do
    clang -O3 -c -DFIRST_PAD_BYTES=$pad -o "$tmp/first.o" first.c
    clang -O3 -c -o "$tmp/pad.o" pad.c
    clang -fuse-ld=$linker -o "$tmp/first" "$tmp/first.o" "$tmp/pad.o"
    printf 'padding object linked first,  %s, %4d: ' $linker $pad; show "$tmp/first"
  done
done
