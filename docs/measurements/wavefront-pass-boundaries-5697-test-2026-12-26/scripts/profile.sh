#!/usr/bin/env bash
set -euo pipefail
test "${BUSTER_9700X_HELD:-}" = 1
for pad in 0 512 1024; do
    "bin/stock$pad" --dump bin/sqlite3.wfir --kernel match --iters 1800
done
