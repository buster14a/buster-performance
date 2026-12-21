#!/usr/bin/env bash
# extract.sh CORPUS: one line per compiler IBS sample: rip op_data op_data3 lin_addr (hex). Run under exclusive.sh.
set -euo pipefail
WORK="$HOME/buster-fast-bench/census-facts-01TiDLns"
CORPUS="$1"
df="$WORK/raw_data/$CORPUS.data"
out="$WORK/raw_data/$CORPUS.samples.tsv.zst"
thr=$(perf report -D -i "$df" 2>/dev/null | grep -c 'PERF_RECORD_THROTTLE' || true)
perf report -D -i "$df" 2>/dev/null | awk '
  /^IbsOpRip:/ { rip = $2; d = "0"; d3 = "0"; la = "0"; next }
  /^ibs_op_data:/ { d = $2; next }
  /^ibs_op_data3:/ { d3 = $2; next }
  /^IbsDCLinAd:/ { la = $2; next }
  /thread: buster-wf-cc-ma/ { print rip "\t" d "\t" d3 "\t" la; n += 1; next }
  /PERF_RECORD_SAMPLE/ { all += 1 }
  END { print "#samples_compiler=" n " samples_all=" all > "/dev/stderr" }' 2> "$WORK/raw/captures/$CORPUS.extract.txt" | zstd -q -9 -o "$out" -f
echo "throttle=$thr" >> "$WORK/raw/captures/$CORPUS.extract.txt"
cat "$WORK/raw/captures/$CORPUS.extract.txt"; ls -la "$out"
