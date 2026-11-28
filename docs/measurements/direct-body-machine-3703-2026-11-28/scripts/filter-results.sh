#!/bin/bash
# filter-results.sh FROM TO: the 9700X's result files copied into the record, without the lock's lines that name
# other sessions' work (a "waiting for the 9700X, held by" line and the title and link lines after it).
from=$1; to=$2
mkdir -p "$to"
for f in "$from"/*.txt; do
    awk '/^exclusive\.sh: waiting for the 9700X/ { skip = 1; next } skip && /^  (title|link):/ { next } { skip = 0; print }' "$f" > "$to/$(basename "$f")"
done
