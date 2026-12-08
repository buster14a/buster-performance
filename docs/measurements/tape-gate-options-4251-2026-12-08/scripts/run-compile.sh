#!/bin/bash
# The compile half alone (buster#4251's input and output forms, whose objects are the plain -c's, byte for byte): setup
# (the lists for MODE), each corpus's compile job (sqliteplain is G2), the summary.
set -uo pipefail
cd "$(dirname "$0")"
. ./common.sh
./setup.sh || { echo setup-failed; exit 1; }
echo setup-done $(date -Is)
for corpus in sqlite lua empty sqliteplain; do ./compile-job.sh $corpus 11; done
./compile-job.sh musl 5
echo compiles-done $(date -Is)
./summarize.sh
echo all-done $(date -Is)
