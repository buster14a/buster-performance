#!/bin/bash
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
set -euo pipefail
measure() {
    echo "$(date -u +%T) $*"
    bash hold.sh "$1" "$2" >"data/$1-$2.log" 2>&1 || { tail -38 "data/$1-$2.log"; exit 1; }
    sleep 1
}
case $1 in
    default)
        measure layout 0
        for pad in 0 528 1584 3232; do measure fresh "$pad"; done
        for pad in 3232 1584 528 0; do measure new "$pad"; done
        for pad in 528 3232 0 1584; do measure native "$pad"; done
        measure pmu 0
        ;;
    independent)
        measure independent-layout 0
        for pad in 1584 0 3232 528; do measure independent "$pad"; done
        ;;
    *) exit 2 ;;
esac
echo "complete $(date -u +%T)"
