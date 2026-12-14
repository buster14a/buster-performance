#!/usr/bin/env bash
set -euo pipefail

variant="$1"
root="$(cd "$(dirname -- "$0")" && pwd)"
cd "$root/tree"
record_paths=$(mktemp)
record_env=$(mktemp)
trap 'rm -f "$record_paths" "$record_env"' EXIT
GITHUB_PATH="$record_paths" GITHUB_ENV="$record_env" bash tools/ci/setup-benchpress.sh
while IFS= read -r entry; do export PATH="$entry:$PATH"; done < "$record_paths"
while IFS= read -r entry; do export "$entry"; done < "$record_env"
export BUSTER_HOST_ARCH=znver5
./build.sh --config Release --jobs 8
cp -L build/compiler "$root/compiler-$variant"
