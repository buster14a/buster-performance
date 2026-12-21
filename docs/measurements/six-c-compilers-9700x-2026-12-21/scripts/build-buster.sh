#!/usr/bin/env bash
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
# Build Buster Wavefront's 0C in-process driver from a pinned source tree with the 9700X's clang.
set -euo pipefail
root=${1:?usage: build-buster.sh ROOT LOG}
log=${2:?usage: build-buster.sh ROOT LOG}
cd "$root/buster"
mkdir -p build
exec > "$log" 2>&1
set -x
readlink -f /usr/bin/clang
/usr/bin/clang --version | head -2
/usr/bin/clang -O3 -march=znver5 -fwrapv -funsigned-char -fno-strict-aliasing -fno-stack-protector \
    -Wall -Wextra -Werror -static \
    -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info -Wl,-e,wf_cc_start \
    -Isrc tools/wavefront/wf_cc.c -o build/buster-wf-cc
sha256sum build/buster-wf-cc
