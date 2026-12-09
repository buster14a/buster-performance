#!/bin/bash
# G2 alone: setup (the two trees and the lists) and the plain -c sqlite3.c's compile job, head against base.
set -uo pipefail
cd "$(dirname "$0")"
. ./common.sh
./setup.sh || { echo setup-failed; exit 1; }
echo setup-done $(date -Is)
./compile-job.sh sqliteplain 11
./summarize.sh
echo all-done $(date -Is)
