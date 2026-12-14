#!/usr/bin/env bash
set -euo pipefail

case_dir="$(cd "$(dirname -- "$0")" && pwd)"
suite="$1"
cd "$case_dir/tree"
"$case_dir/compiler-head" "$suite" --cross-check
