#!/bin/bash
# After the compile jobs: the links again (tcc's builds linked by tcc; musl's crti/crtn), then every runtime job as its
# own waiter.
set -uo pipefail
cd "$(dirname "$0")"
. ./common.sh
rm -rf $W/results/runtime $W/results/link.done $W/results/musl-link.done
./link.sh
echo link-done $(date -Is)
./musl-link.sh
echo musl-link-done $(date -Is)
for p in musl speedtest1 arithmetic calls closures strings tables; do ./runtime-job.sh $p 11 & done
wait
echo all-done $(date -Is)
