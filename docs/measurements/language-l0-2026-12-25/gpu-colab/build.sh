#!/bin/sh
# Compiles kernel.c to PTX with buster's pinned clang 23. sm_75 PTX runs on every GPU of Colab, from the T4 to Blackwell:
# the driver compiles it for the card.
# Set GPU_ARCH=sm_120 for code that only Blackwell runs.
set -eu
cd "$(dirname "$0")"
clang --target=nvptx64-nvidia-cuda -march="${GPU_ARCH:-sm_75}" -O3 -ffreestanding -nogpulib -S \
    -o "${1:-kernel.ptx}" kernel.c
