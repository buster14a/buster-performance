#!/bin/sh
# Compiles kernel.c to PTX with buster's pinned clang 23. sm_90 PTX also runs on Blackwell: the driver compiles it.
# Set GPU_ARCH=sm_120 for code that only Blackwell runs.
set -eu
cd "$(dirname "$0")"
clang --target=nvptx64-nvidia-cuda -march="${GPU_ARCH:-sm_90}" -O3 -ffreestanding -nogpulib -S \
    -o "${1:-kernel.ptx}" kernel.c
