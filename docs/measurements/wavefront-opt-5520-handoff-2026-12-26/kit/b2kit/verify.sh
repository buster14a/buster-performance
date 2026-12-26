set -euo pipefail
for d in raddbg sqlite3 lvm; do
    for a in base "$1"; do
        "./$a-0" --dump "$d.wfir" --verify --dump-mop "$a-$d.mop"
        sha256sum "$a-$d.mop"
    done
    cmp "base-$d.mop" "$1-$d.mop"
done
