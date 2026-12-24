#!/bin/bash
# san1.sh TREE OUT: buster-wf-opt with AddressSanitizer and UBSan
z=(-march=x86-64-v4 -maes -mgfni -mvaes -mavx512vbmi -mavx512vbmi2 -mavx512vpopcntdq -mavx512bitalg -mavx512vnni -mtune=znver5)
cd $1 && clang -O0 -g1 -fsanitize-ignorelist=/tmp/claude-0/s/895168080754/scratchpad/tools/san.ignore "${z[@]}" -fno-strict-aliasing -fsanitize=address,undefined -fno-omit-frame-pointer -Isrc -w tools/wavefront/wf_opt_cc.c -o $2 -lm
