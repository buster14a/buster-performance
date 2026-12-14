#!/bin/bash
set -euo pipefail
D=$HOME/buster-fast-bench/4273-antigravity
DW=/dev/shm/4273-antigravity/daemon-verify
cleanup() {
    $D/bin/buster-ld-wave6 --stop --socket "$DW/ld.sock" >/dev/null 2>&1 || true
    rm -rf "$DW"
}
trap cleanup EXIT
python3 "$D/scripts/verify-daemon-wave6.py"
