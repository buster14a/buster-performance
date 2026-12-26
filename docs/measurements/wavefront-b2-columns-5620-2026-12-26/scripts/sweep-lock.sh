#!/usr/bin/env bash
set -euo pipefail
exec "$HOME/buster-fast-bench/exclusive.sh" timeout -k 8 140 bash ../scripts/in-hold.sh "$@"
