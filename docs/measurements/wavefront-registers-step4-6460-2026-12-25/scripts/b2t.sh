#!/bin/bash
# Builds wf_opt_b2_test of the branch into build/, or of another folder: b2t.sh [TREE] [OUT]
T=${1:-/home/user/buster-6460}; O=${2:-$T/build/wf_opt_b2_test}
cd "$T" || exit 1
read -ra H <<< "$(BUSTER_HOST_ARCH=vector ./build.sh print-host-flags | tr '\0' ' ')"
clang -std=c17 -O3 "${H[@]}" -fno-strict-aliasing -Wall -Wextra -Werror -Wno-unused-function -Isrc -Itools/wavefront tools/wavefront/wf_opt_b2_test.c -o "$O" -lm
