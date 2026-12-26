#!/usr/bin/env bash
# Separate lock requests for the standard gates and the extended CI checks.
set -eu
bash scripts/hold.sh gates 1200 gates
status=0
for check in msan tsan csmith host m0; do
    sleep 30
    bash scripts/hold.sh "$check" 1200 "$check" || status=1
done
exit "$status"
