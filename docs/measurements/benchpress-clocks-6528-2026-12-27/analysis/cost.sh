#!/bin/bash
# Called once by the existing host wrapper, after normal settling.
set -euo pipefail
test "${BUSTER_9700X_HELD:-}" = 1
export LC_ALL=C
export BUSTER_CAMPAIGN_DIRECTORY="$(realpath ../6528-codex-sweep-64037b9b36656297)"
test "$(sha256sum "$BUSTER_CAMPAIGN_DIRECTORY/manifest" |cut -c1-16)" = 64037b9b36656297
sha256sum -c check-cost.sha256
sha256sum /usr/lib/libcrypto.so.3
snapshot() {
    date -u '+%FT%TZ'
    cut -d' ' -f1-4 /proc/loadavg
    ps -eo psr,pcpu,etimes,comm --sort=-pcpu | head
}
snapshot >cost-before.txt
taskset -c 2 ./check-cost 8 >cost.tsv
snapshot >cost-after.txt
wc -l cost.tsv
