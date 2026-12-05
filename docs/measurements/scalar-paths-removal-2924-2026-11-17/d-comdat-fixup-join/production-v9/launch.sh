#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
EXCLUSIVE_OWNER=Codex-3453-COMDAT EXCLUSIVE_TITLE='COMDAT fixup batching exact native Release build' EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3453 \
    "$HOME/buster-fast-bench/exclusive.sh" timeout -k 10 540 ./build-native.sh > build.log 2>&1
./qualify.sh
