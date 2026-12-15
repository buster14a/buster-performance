#!/usr/bin/env bash
# Size limits for new evidence (AGENTS.md, "Size limits"): every file a push adds or changes stays under
# FILE_LIMIT bytes (PACKED_LIMIT for already-compressed files, which git cannot shrink), and every record directory it
# touches under RECORD_LIMIT bytes, unless the record is listed in .github/size-exceptions.txt. Sessions download the
# whole tree of main, so each byte here costs every session; bigger files are committed and then removed with archive.sh.
#
#   check-sizes.sh BEFORE AFTER   commits to compare; BEFORE may be all zeros (a new branch): then only AFTER's own
#                                 changes against its first parent are checked
#
# Run from a checkout of AFTER whose touched records are present (a sparse checkout is enough).
set -euo pipefail
before=$1
after=$2
file_limit=${FILE_LIMIT:-1000000}
packed_limit=${PACKED_LIMIT:-65536}
record_limit=${RECORD_LIMIT:-50000000}
exceptions=.github/size-exceptions.txt
if [ -z "${before//0/}" ] || ! git cat-file -e "$before^{commit}" 2> /dev/null; then
    before=$after^
fi
failed=0
changed=$(git diff --no-renames --diff-filter=AM --name-only "$before" "$after")
while IFS= read -r path; do
    [ -n "$path" ] || continue
    size=$(stat -c %s -- "$path")
    limit=$file_limit
    case $path in
    *.gz | *.xz | *.zst | *.bz2 | *.tgz | *.zip | *.7z | *.npz | *.png | *.jpg) limit=$packed_limit ;;
    esac
    if [ "$size" -gt "$limit" ]; then
        echo "::error file=$path::$path is $size bytes; the limit for this file is $limit: commit it, then remove it with .github/scripts/archive.sh (AGENTS.md, Size limits)"
        failed=1
    fi
done <<< "$changed"
records=$(printf '%s\n' "$changed" | sed -n 's|^\(docs/measurements/[^/]*\)/.*|\1|p' | sort -u)
while IFS= read -r record; do
    [ -n "$record" ] || continue
    if [ -f "$exceptions" ] && grep -qxF -- "${record#docs/measurements/}" <(sed 's/[[:space:]]*#.*//' "$exceptions"); then
        continue
    fi
    size=$(du -sb --apparent-size -- "$record" | cut -f1)
    if [ "$size" -gt "$record_limit" ]; then
        echo "::error file=$record::$record holds $size bytes; the limit for one record is $record_limit (AGENTS.md, Size limits)"
        failed=1
    fi
done <<< "$records"
if [ "$failed" = 0 ]; then
    echo "Sizes: $(printf '%s\n' "$changed" | grep -c . || true) changed files and $(printf '%s\n' "$records" | grep -c . || true) records within the limits"
fi
exit $failed
