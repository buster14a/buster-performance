#!/bin/bash
set -euo pipefail
D=$HOME/buster-fast-bench/4608-antigravity
DW=/dev/shm/4608-antigravity/daemon-verify
cleanup() {
    $D/bin/buster-ld-cur --stop --socket $DW/ld.sock >/dev/null 2>&1 || true
    rm -rf $DW
}
trap cleanup EXIT
python3 $D/scripts/verify-daemon-4608.py
