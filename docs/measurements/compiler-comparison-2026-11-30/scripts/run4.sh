#!/bin/bash
# musl's static build with clang's and gcc's objects rebuilt without the stack protector, then musl's runtime job.
set -uo pipefail
cd "$(dirname "$0")"
. ./common.sh
rm -rf $W/results/runtime/musl $W/results/musl-link.done
./musl-link.sh
echo musl-link-done $(date -Is)
./runtime-job.sh musl 11
echo musl-done $(date -Is)
