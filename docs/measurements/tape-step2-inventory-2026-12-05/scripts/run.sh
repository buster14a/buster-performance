#!/bin/bash
# The whole inventory in order; each step takes the lock for itself.
set -uo pipefail
S=$(dirname "$0")
bash $S/setup.sh && bash $S/gate.sh && bash $S/census.sh tests cts sqlite lua musl
echo done
