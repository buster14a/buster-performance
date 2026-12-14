#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname -- "$0")"
source ./settings.sh
bundle_round=$1
./bench-run.sh tokens1 "$bundle_round" calls base ppnop entry9 tail18 >"logs/tokens1-calls-r$bundle_round.log" 2>&1
./bench-run.sh tokens2 "$bundle_round" calls base ppnop entry9 tail18 >"logs/tokens2-calls-r$bundle_round.log" 2>&1
./bench-run.sh idiv-operations "$bundle_round" arithmetic base idivsame idivrename idivlea >"logs/idiv-operations-arithmetic-r$bundle_round.log" 2>&1
