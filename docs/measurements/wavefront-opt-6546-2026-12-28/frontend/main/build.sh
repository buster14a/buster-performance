#!/usr/bin/env bash
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Use a repository that already contains both commits. Do not fetch or touch its index.
set -euo pipefail
export LC_ALL=C BUSTER_TOOLCHAIN=path GIT_NO_LAZY_FETCH=1 GIT_NO_REPLACE_OBJECTS=1
if [[ $# != 2 ]]; then
    echo "usage: bash build.sh BUSTER_REPOSITORY NEW_DIRECTORY" >&2
    exit 2
fi
q=$(cd "$(dirname "$0")" && pwd -P)
repo=$(realpath -e -- "$1")
mapfile -t pair < "$q/revision.txt"
hash=${pair[0]}
test "$(git -C "$repo" rev-parse "$hash^{tree}")" = "${pair[1]}"
mkdir -- "$2"
cd -- "$2"
git -C "$repo" archive "$hash" src build.sh cmake CMakeLists.txt | tar -xf -
mapfile -d '' -t host < <(BUSTER_HOST_ARCH=vector ./build.sh print-host-flags)
test "${#host[@]}" -gt 3
clang "${host[@]}" -O3 -fno-strict-aliasing -fsigned-char -ffp-contract=off -Wall -Wextra -Werror \
    -Isrc -fno-pie -S src/buster/app/opt.c -o current.s
clang -fno-pie current.s -o buster-opt -static -Wl,--wrap=__register_frame_info \
    -Wl,--wrap=__deregister_frame_info -Wl,-e,wf_cc_start
sha256sum current.s buster-opt
sha256sum --quiet -c "$q/drivers.sha256"
nm buster-opt > symbols.txt
if grep -E 'wf_opt_(record_file_decl_cold|parse_file_decl_tokens_cold|parse_param_list_flat|record_struct_fields_cold|intern_type|make_func|project_cold)' symbols.txt; then
    exit 1
fi
mkdir prototype
git -C "$repo" archive e1ac7d45ca1ba73c56f0ffa3cfbf064d7848eb41 src/tests/compiler/gates_objcheck.c \
    | tar -C prototype -xf -
echo "PASS $hash and recorded compiler hashes"
