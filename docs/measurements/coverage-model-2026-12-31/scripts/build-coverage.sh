#!/usr/bin/env bash
# build-coverage.sh REV: buster-cc and buster-opt of REV with clang's source coverage, into $COV/cover/{cc,opt}, from a copy of the tree in which
# wf_sys_exit, the drivers' own way out, writes the profile first. They start as any program does, not at wf_cc_start.
set -euo pipefail
cov=${COV:-/dev/shm/cov}
rev=$1
host=(-march=x86-64-v4 -maes -mgfni -mvaes -mavx512vbmi -mavx512vbmi2 -mavx512vpopcntdq -mavx512bitalg -mavx512vnni -mtune=znver5)
mkdir -p "$cov/cover"
rm -rf "$cov/cover/src"
mkdir "$cov/cover/src"
git -C "$cov/src-$rev" archive HEAD src | tar -x -C "$cov/cover/src"
cd "$cov/cover/src"
perl -0pi -e 's/(__attribute__\(\(noreturn\)\) static inline void wf_sys_exit\(int code\)\n\{\n)/extern int __llvm_profile_write_file(void);\n$1    (void)__llvm_profile_write_file();\n/' src/buster/os.h
grep -q __llvm_profile_write_file src/buster/os.h
for w in cc opt; do
    clang -O0 "${host[@]}" -fno-strict-aliasing -fsigned-char -ffp-contract=off -fno-pie -no-pie -w -Isrc -fprofile-instr-generate -fcoverage-mapping "src/buster/app/$w.c" -o "$cov/cover/$w" -lm &
done
wait
ls -la "$cov/cover/cc" "$cov/cover/opt"
