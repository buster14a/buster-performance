#!/bin/bash
# prune.sh DIR...: the record's stderr files, most of them musl's same 300 KB of warnings, replaced by DIR/stderr.md5
# (each file's bytes, lines, md5 and the md5 of its lines sorted: a parallel build's lines come in any order) and one
# sample per corpus directory (the first nonempty one, kept as is).
set -euo pipefail
for top in "$@"; do
    for d in $(find "$top" -type d); do
        ls "$d"/*.stderr.* > /dev/null 2>&1 || continue
        : > "$d/stderr.md5"
        kept=""
        for f in $(ls "$d"/*.stderr.* | sort -V); do
            printf '%s %s %s %s %s\n' "$(basename "$f")" "$(wc -c < "$f")" "$(wc -l < "$f")" "$(md5sum < "$f" | cut -c1-32)" "$(sort "$f" | md5sum | cut -c1-32)" >> "$d/stderr.md5"
            if [ -z "$kept" ] && [ -s "$f" ]; then kept=$f; continue; fi
            rm -f "$f"
        done
    done
done
