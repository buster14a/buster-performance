#!/usr/bin/env bash
set -euo pipefail
EXCLUSIVE_OWNER="agy-5965" \
EXCLUSIVE_TITLE="Wavefront: time -enable-ipra per driver (#5965)" \
EXCLUSIVE_LINK="https://github.com/buster14a/buster/issues/5965" \
exec "$HOME/buster-fast-bench/exclusive.sh" "$@"
