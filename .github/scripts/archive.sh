#!/usr/bin/env bash
# Move bulky files off main's tree (AGENTS.md, Size limits). Sessions clone main's last 50 commits, so a file that a
# later commit removes stops costing them once it ages out of that window, while main's history keeps it for good.
#
#   archive.sh FILE...   e.g. archive.sh docs/measurements/my-record-1234/perf.data.xz
#
# Each FILE must be committed, unchanged, in HEAD. Removes the files from the index and the working tree and appends
# their path, size, blob and HEAD's commit to their record's ARCHIVED.tsv, staged. Then commit, and push both commits
# together, so the size check sees only the removal:
#
#   git commit -m "..." && git push origin HEAD:main
#
# Get an archived file back with the two commands ARCHIVED.tsv's header gives.
set -euo pipefail
[ $# -ge 1 ] || { sed -n '2,13p' "$0"; exit 2; }
source_commit=$(git rev-parse HEAD)
for path in "$@"; do
    case $path in
    docs/measurements/*/*) ;;
    *) echo "archive.sh: $path is not inside a record under docs/measurements/" >&2; exit 1 ;;
    esac
    blob=$(git rev-parse -q --verify "HEAD:$path") || { echo "archive.sh: $path is not committed in HEAD" >&2; exit 1; }
    [ "$(git hash-object -- "$path")" = "$blob" ] || { echo "archive.sh: $path differs from HEAD's" >&2; exit 1; }
done
for path in "$@"; do
    rest=${path#docs/measurements/}
    record=docs/measurements/${rest%%/*}
    manifest=$record/ARCHIVED.tsv
    if [ ! -f "$manifest" ]; then
        printf '# Files moved off main (AGENTS.md, Size limits); the commit holds them at %s/PATH. Get one with:\n' "$record" > "$manifest"
        printf '#   git fetch origin COMMIT --no-tags --depth 1 --filter=blob:none\n' >> "$manifest"
        printf '#   git restore --source COMMIT -- %s/PATH\n' "$record" >> "$manifest"
        printf '# path\tbytes\tblob\tcommit\n' >> "$manifest"
    fi
    printf '%s\t%s\t%s\t%s\n' "${path#"$record"/}" "$(stat -c %s -- "$path")" "$(git rev-parse "HEAD:$path")" "$source_commit" >> "$manifest"
    git rm -q -- "$path"
    git add -- "$manifest"
done
echo "archive.sh: $# files archived from $source_commit; now commit, then push both commits: git push origin HEAD:main"
