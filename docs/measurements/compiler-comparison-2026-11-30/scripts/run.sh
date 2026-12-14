#!/bin/bash
# The whole series, detached: setup (one hold), every compile job as its own waiter, the link (one hold), then every
# runtime job as its own waiter.
set -uo pipefail
cd "$(dirname "$0")"
. ./common.sh
for corpus in $CORPORA; do
    rounds=5; [ $corpus = musl ] && rounds=3
    for c in $CONFIGS; do ./compile-job.sh $corpus $c $rounds & done
done
wait
echo compiles-done $(date -Is)
./link.sh
echo link-done $(date -Is)
./musl-link.sh
echo musl-link-done $(date -Is)
for p in musl speedtest1 arithmetic calls closures strings tables; do ./runtime-job.sh $p 11 & done
wait
echo all-done $(date -Is)
