#!/usr/bin/env bash
set -uo pipefail
source /workspace/scratch/99a551fac3d0/toolchain/env.sh
repo=/workspace/scratch/99a551fac3d0/buster
out=/workspace/scratch/99a551fac3d0/sanitizer-2546
cd "$repo"
export ASAN_SYMBOLIZER_PATH=/workspace/scratch/99a551fac3d0/toolchain/llvm/bin/llvm-symbolizer
export ASAN_OPTIONS=halt_on_error=1:abort_on_error=0:exitcode=86:detect_leaks=1:detect_stack_use_after_return=1:strict_string_checks=1:check_initialization_order=1:symbolize=1
export UBSAN_OPTIONS=halt_on_error=1:exitcode=86:print_stacktrace=1:symbolize=1
set -x
timeout 300 "$out/link-harness" test-snapshot > "$out/test-snapshot.log" 2>&1
snapshot_status=$?
timeout 300 "$out/link-harness" test-bind > "$out/test-bind.log" 2>&1
bind_status=$?
printf 'test-snapshot\t%s\ntest-bind\t%s\n' "$snapshot_status" "$bind_status" > "$out/results.tsv"
