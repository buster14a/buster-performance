#!/usr/bin/env bash
# Materialize only pinned local git objects. No fetch, installation or benchmark.
set -euo pipefail
export LC_ALL=C
pin=b8c15cfef27ca829b57a8b41702aff241bd9238f
root=$(git rev-parse --show-toplevel)
out=$1
mkdir -p "$out"
out=$(realpath "$out")
cd "$root/docs/measurements"
clock=benchpress-clocks-6528-2026-12-27/controls
plant=sweep-cells-at-once-2026-12-28
# Direct cc sweeps with a machine file or a sibling report confirming the CPU.
# Explicit list reproduced from the pinned tree, never follow new tip.
git ls-tree -r --name-only "$pin" -- . | grep -E '^[^/]*2026-12-2[4-9]/.*/raw/p0-sqlite3.raw$' | sed 's@/raw/p0-sqlite3.raw$@@' > "$out/dirs"
mapfile -t dirs < "$out/dirs"
git archive "$pin" -- "${dirs[@]}" "$clock" "$plant" | tar -xf - -C "$out" --wildcards     '*/manifest' '*/machine' '*/raw/*.raw' '*/report.*' '*/table.md' "$clock/*" "$plant/*"
cd "$out"
for id in 64037b9b36656297 8d50b450355d9906; do
    (cd "$clock/$id"
     git -C "$root" show "6c42cf3b2f30fe019ec43a0e8d29108a50c2163b:docs/measurements/$clock/$id/raw.tar.xz" | tar -xJf - raw
     sha256sum --quiet -c raw.sha256)
    echo "$clock/$id" >> dirs
done
git -C "$root" show "b72c1bdd486a728dbacbce7c28d5a6e678eee463:docs/measurements/$plant/planted.tar.xz" | tar -xJf - --wildcards 'k[123]/alone/*'
: > excluded.tsv
while read -r dir; do
    if [[ ! -f $dir/manifest ]]; then continue; fi
    read -r list flag _ < "$dir/manifest"
    if [[ $flag != '-' && $dir != "$clock/"* ]]; then continue; fi
    hash=$(sha256sum < "$dir/manifest")
    id=${hash:0:16}
    evidence=
    for f in "$dir"/{machine,report.*,table.md}; do
        if [[ -f $f ]] && grep -q 'AMD Ryzen 7 9700X' "$f" && { [[ $f == */machine ]] || grep -q "$id" "$f"; }; then
            evidence=${f##*/}
            break
        fi
    done
    if [[ -z "$evidence" ]]; then
        printf '%s\t%s\tno_local_cpu_witness\n' "$id" "$dir" >> excluded.tsv
        continue
    fi
    printf '%s\t%s\t%s\t%s\t%s\n' "${hash:0:64}" "$dir" "$evidence" "$list" "$(find "$dir/raw" -name '*.raw' | wc -l)"
done < dirs > sources.tsv
# Hash all selected cell bytes as an independent reproducibility check.
while read -r hash dir _; do
    (cd "$dir"; sha256sum raw/*.raw) | sha256sum | cut -c1-64
done < sources.tsv > raw-digests
paste sources.tsv raw-digests > inputs.tsv
awk -F '\t' 'NR>1 && $1=="64037b9b36656297"{print $3,$4,$5,$6,$7,$8}' "$clock/costs.tsv" > clocks
for k in 1 2 3; do
    awk -v k="$k" '$1=="alone" && $3=="cpu2" && $4=="rc=0" {print k,$2}' "$plant/planted-k$k.log"
done > plants
