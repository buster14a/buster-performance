#!/bin/bash
# musl's static build again (mallocng by each config, the shared pieces Zig's copy leaves out), after run2's musl
# runtime job (which had no binaries) ends, then musl's runtime job.
set -uo pipefail
cd "$(dirname "$0")"
. ./common.sh
until [ -f $W/results/runtime/musl/done ]; do sleep 10; done
rm -rf $W/results/runtime/musl $W/results/musl-link.done
./musl-link.sh
echo musl-link-done $(date -Is)
./runtime-job.sh musl 11
echo musl-done $(date -Is)
