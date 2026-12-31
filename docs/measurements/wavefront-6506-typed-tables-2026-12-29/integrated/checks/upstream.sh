#!/bin/bash
# Diagnose which gaps predate the merge. Run at the PR head with the inspection main in history.
set -euo pipefail
export LC_ALL=C
here=$(cd "$(dirname "$0")" && pwd)
d=$(realpath -m "$1")
mkdir "$d"
git archive 121f20e2cd45f65504e7a6a24e8e15cac48b23d1 src |tar -x -C "$d"
mapfile -d '' -t zen < <(BUSTER_HOST_ARCH=vector ./build.sh print-host-flags)
cd "$d"
for mode in cc opt; do
    read -r -a opts < <(sed -n "s/^buster-$mode compile //p" src/buster/app/drivers.flags)
    read -r -a link < <(sed -n "s/^buster-$mode link //p" src/buster/app/drivers.flags)
    clang "${zen[@]}" "${opts[@]}" -Isrc "src/buster/app/$mode.c" "${link[@]}" -o "buster-$mode"
done
cp "$here/../../checks/constraints.sh" .
grep -E '^(rank|unused)\|' "$here/../../checks/constraints.txt" >constraints.txt
# Pass the same checkout twice. This is a standalone diagnostic observation.
bash constraints.sh "$d" "$d" |cut -f1-6 |sed '1s/parent$/upstream/'
