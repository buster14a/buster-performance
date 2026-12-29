#!/usr/bin/env bash
set -euo pipefail
D="$HOME/buster-fast-bench/6039-agy"
I="$D/wavefront-inputs"
K="/dev/shm/agy-6039-ibs-$$"
mkdir -p "$K" "$D/out/ibs"
trap 'rm -rf "$K"' EXIT

for arm in main_p0 main_hotbe_1584 main_hotbe_2048 main_p1584; do
  cp "$D/bin/exp1b/$arm" "$K/bin"
  perf record -q --raw-samples -e ibs_fetch/swfilt=1/u -c 20000 -o "$K/${arm}.data" -- \
    taskset -c 2 bash -c 'for _ in $(seq 20); do "$1" -w -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION -I"$2/corpus/sqlite" "$2/corpus/sqlite/sqlite3.c" -o "$3/s.o" >/dev/null || exit 1; done' _ "$K/bin" "$I" "$K"
  perf report -D -i "$K/${arm}.data" 2>/dev/null | awk '
    /^ibs_fetch_ctl:/ {
      ic = oc = l2 = lat = 0;
      for (i = 1; i <= NF; i++) {
        if ($i == "IcMiss") ic = $(i + 1);
        if ($i == "FetchOcMiss") oc = $(i + 1);
        if ($i == "L2Miss") l2 = $(i + 1);
        if ($i == "Lat") lat = $(i + 1);
      }
    }
    /^IbsFetchLinAd:/ { a = $2 }
    /PERF_RECORD_SAMPLE/ {
      if (a != "") print a "\t" ic "\t" oc "\t" l2 "\t" lat;
      a = "";
    }
  ' > "$D/out/ibs/${arm}_sqlite3.tsv"
  echo "$arm lines=$(wc -l < "$D/out/ibs/${arm}_sqlite3.tsv")"
done
echo "IBS_DONE"
