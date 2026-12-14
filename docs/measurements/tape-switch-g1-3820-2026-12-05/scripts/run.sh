#!/bin/bash
# The whole series, detached, each step its own lock hold: setup (the build), the census of reasons, each corpus's
# compile job, the links, then each program's runtime job.
set -uo pipefail
cd "$(dirname "$0")"
. ./common.sh
./setup.sh
echo setup-done $(date -Is)
./census.sh
echo census-done $(date -Is)
for corpus in sqlite lua empty; do ./compile-job.sh $corpus 11; done
./compile-job.sh musl 5
echo compiles-done $(date -Is)
./link.sh
./musl-link.sh
echo links-done $(date -Is)
for p in speedtest1 musl arithmetic calls closures strings tables; do ./runtime-job.sh $p 11; done
echo all-done $(date -Is)
