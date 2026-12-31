#!/usr/bin/env bash
# build-fuzz.sh REV...: each revision's own libFuzzer target of the C compiler, as hosts.yml builds it, into $COV/fuzz/REV.
set -euo pipefail
cov=${COV:-/dev/shm/cov}
host=(-march=x86-64-v4 -maes -mgfni -mvaes -mavx512vbmi -mavx512vbmi2 -mavx512vpopcntdq -mavx512bitalg -mavx512vnni -mtune=znver5)
mkdir -p "$cov/fuzz"
for rev in "$@"; do
    (
        cd "$cov/src-$rev"
        f=src/tests/compiler/fuzz.c
        [ -e "$f" ] || f=tools/wavefront/wf_fuzz.c
        clang -O1 -g "${host[@]}" -fno-strict-aliasing -fsanitize=fuzzer,address,undefined -fno-omit-frame-pointer -DBUSTER_WF_CHECK_LABELS=1 -w -Isrc "$f" -o "$cov/fuzz/$rev" -lm
    ) &
done
wait
ls -la "$cov/fuzz"
