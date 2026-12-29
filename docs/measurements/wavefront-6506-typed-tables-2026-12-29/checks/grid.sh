#!/bin/bash
# Keep each seed and each oracle output. A failed comparison exits the run.
set -euo pipefail
export LC_ALL=C
here=$(cd "$(dirname "$0")" && pwd)
base=$(realpath "$1")
candidate=$(realpath "$2")
out=$(realpath -m "$3")
mkdir -p "$out"
for driver in cc opt; do
    level=-O0
    if [[ $driver == opt ]]; then level=-O2; fi
    while read -r series lo hi rows; do
        name="$driver-$series-$lo-$hi-$rows"
        bash "$here/differential.sh" "$base/buster-$driver" "$candidate/buster-$driver" "$level" "$series" "$lo" "$hi" "$rows" >"$out/$name.tsv"
        test "$(wc -l <"$out/$name.tsv")" = "$((hi-lo+2))"
    done < "$here/grid.txt"
    awk 'NR==1 || FNR!=1' "$out/$driver-"*.tsv >"$out/$driver.tsv"
done
diff -u <(cut -f 1,3-6 "$out/cc.tsv") <(cut -f 1,3-6 "$out/opt.tsv")
