#!/bin/bash
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Extract, cross-check, analyze, compress streams, enforce buster-performance size caps,
# and seal SHA256SUMS for a completed 7-cycle trace stage.
#
# Usage:
#   bash scripts/package-evidence.sh STAGE_DIR OUT_EVIDENCE_DIR
set -euo pipefail
export LC_ALL=C SOURCE_DATE_EPOCH=1700000000

if [[ $# -ne 2 ]]; then
    echo "usage: $0 STAGE_DIR OUT_EVIDENCE_DIR" >&2
    exit 2
fi

STAGE=$1
OUT=$2
CC=${CC:-cc}
CFLAGS=${CFLAGS:-"-std=c17 -O2 -Wall -Wextra -Werror"}

tmp=$(mktemp -d)
trap 'rm -rf -- "$tmp"' EXIT

mkdir -p "$OUT/holds" "$OUT/queue" "$OUT/host_info" "$OUT/elf" "$OUT/disasm" \
         "$OUT/lists" "$OUT/streams" "$OUT/records" "$OUT/tables"

grep -E '  f0-(0|1056)$' "$STAGE/lists.sha256" > "$OUT/lists.sha256"
test "$(wc -l < "$OUT/lists.sha256")" = 2
cp "$STAGE/lists/f0-0" "$STAGE/lists/f0-1056" "$OUT/lists/"
cp "$STAGE/holds/"*.log "$OUT/holds/"
cp "$STAGE/host_info/"* "$OUT/host_info/"
cp "$STAGE/elf/"* "$OUT/elf/"
cp "$STAGE/disasm/"* "$OUT/disasm/"

# Copy lock-wrapper outer streams and seal their hashes (inspect before publishing)
cp "$STAGE/queue/"*.outer "$OUT/queue/"
(cd "$OUT/queue" && sha256sum *.outer) > "$OUT/queue/streams.sha256"

# Concatenate blocks-meta.txt in deterministic cycle order (cyc0..cyc6)
{
    for cyc in 0 1 2 3 4 5 6; do
        bid="cyc${cyc}"
        echo "=== $bid ==="
        cat "$STAGE/blocks/$bid/meta.txt"
    done
} > "$OUT/blocks-meta.txt"

# Compress .script -> .script.xz in OUT/streams and copy compact metadata/receipts
for cyc in 0 1 2 3 4 5 6; do
    bid="cyc${cyc}"
    mkdir -p "$OUT/streams/$bid"
    cp "$STAGE/blocks/$bid/meta.txt" "$OUT/streams/$bid/"
    cp "$STAGE/blocks/$bid/"*.out "$STAGE/blocks/$bid/"*.err "$STAGE/blocks/$bid/"*.stats "$OUT/streams/$bid/"
    for sc in "$STAGE/blocks/$bid/"*.script; do
        base=$(basename "$sc")
        xz -9e -T1 -c "$sc" > "$OUT/streams/$bid/${base}.xz"
    done
done

# Compile and run C17 extractor + independent awk cross-check + C17 dispute analyzer
$CC $CFLAGS "$OUT/tools/extract_trace.c" -o "$tmp/extract_trace"
"$tmp/extract_trace" "$STAGE/blocks" "$OUT/lists" "$OUT/elf" "$OUT/pins" "$OUT/records"

awk -f "$OUT/tools/crosscheck.awk" \
    "$OUT/pins/target-images.sha256" \
    "$OUT/pins/schedule-28.tsv" \
    "$OUT/lists.sha256" \
    "$OUT/lists/f0-0" "$OUT/lists/f0-1056" \
    "$OUT/blocks-meta.txt" \
    "$OUT/elf/"*.sections.tsv \
    "$OUT/records/runs.tsv" \
    "$OUT/records/children-p0.tsv" "$OUT/records/children-p1056.tsv" \
    "$OUT/records/target-mmaps-p0.tsv" "$OUT/records/target-mmaps-p1056.tsv" \
    "$OUT/records/preexec-p0.tsv" "$OUT/records/preexec-p1056.tsv" \
    "$OUT/records/target-events-p0-w03.tsv" "$OUT/records/target-events-p0-w46.tsv" \
    "$OUT/records/target-events-p1056-w03.tsv" "$OUT/records/target-events-p1056-w46.tsv"

$CC $CFLAGS "$OUT/tools/analyze_disputes.c" -o "$tmp/analyze_disputes" -lm
"$tmp/analyze_disputes" "$OUT/records" "$OUT/lists" "$OUT/elf" "$OUT/pins" "$OUT/tables"

# Enforce buster-performance size caps (<=64 KiB per .xz, <=1 MB per text file)
bad_size=0
while IFS= read -r -d '' f; do
    sz=$(stat -c %s "$f")
    if [[ "$f" == *.xz ]]; then
        if (( sz > 65536 )); then
            echo "ERROR: compressed file exceeds 64 KiB ($sz bytes): $f" >&2
            bad_size=1
        fi
    else
        if (( sz > 1000000 )); then
            echo "ERROR: file exceeds 1 MB ($sz bytes): $f" >&2
            bad_size=1
        fi
    fi
done < <(find "$OUT" -type f -print0)
test "$bad_size" = 0

# Seal SHA256SUMS over all files in OUT (excluding SHA256SUMS itself)
(cd "$OUT" && find . -type f ! -name SHA256SUMS | sed 's|^\./||' | sort | xargs sha256sum) > "$OUT/SHA256SUMS"
echo "PACKAGE_OK"
