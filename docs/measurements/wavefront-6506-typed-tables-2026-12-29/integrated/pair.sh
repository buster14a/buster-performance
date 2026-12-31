#!/bin/bash
# Use a fresh WORK for each pair. The runner compares to parent even on the later pair.
set -euo pipefail
export LC_ALL=C
here=$(cd "$(dirname "$0")" && pwd)
root=${WORK:?set WORK as in the reproduction guide}
target=${1:?choose tip or tip3}
case "$target" in
    tip) base=parent; head=tfields ;;
    tip3) base=parent3; head=tnext ;;
    *) exit 2 ;;
esac
mkdir -p "$root/src" "$root/report"
for label in parent "$head"; do
    tree=$label
    if test "$label" = parent; then tree=$base; fi
    bash "$here/variants/reconstruct.sh" "$tree" "$root/src/$label"
    bash "$here/../count/run.sh" "$label" "$root/src/$label"
done
sed "s/qcheck/$head/g" "$here/../count/report.sh" >"$root/report-script.sh"
bash "$root/report-script.sh" "$root/report"
bash "$here/../count/footprint.sh" parent "$head" >"$root/report/footprint.tsv"
for f in cost.tsv objects.sha256 control-objects.sha256 functions.tsv fs-functions.tsv footprint.tsv; do
    diff -u "$here/$target/$f" "$root/report/$f"
done
