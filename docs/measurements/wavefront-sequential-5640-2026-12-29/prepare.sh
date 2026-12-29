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
git archive "$pin" -- "${dirs[@]}" "$clock" "$plant" | tar -xf - -C "$out" --wildcards \
    '*/manifest' '*/machine' '*/build.log' '*/run.log' '*/raw/*.raw' '*/report.*' '*/table.md' "$clock/*" "$plant/*"
git show "$pin:docs/measurements/benchpress-clocks-6528-2026-12-27/probe/cost.tsv" > "$out/loader"
types=wavefront-types-6202-2026-12-24
constants=wavefront-constants-6202-2026-12-24/buster-wf-cc
preamble=wavefront-6333-preamble-bucketing-2026-12-24/sweep
pp=wavefront-pp-bugs-6247-2026-12-25
extra=("$types/sweep-771ec7e-cc" "$types/sweep-c838d87-cc" "$constants" "$preamble" "$pp")
git archive "$pin" -- "${extra[@]}" | tar -xf - -C "$out" --wildcards \
    '*/manifest' '*/machine' '*/raw-*.tar.xz' '*/raw.tgz' '*/table.md' '*/table.txt'
cd "$out"
for dir in "$types"/sweep-*-cc; do
    mkdir -p "$dir/raw"
    for f in "$dir"/raw-*.tar.xz; do tar -xf "$f" -C "$dir/raw"; done
done
tar -xzf "$constants/raw.tgz" -C "$constants" --strip-components=1 results/raw
git -C "$root" show "70a47094d20a93b497ecd3c8ed57255fda2da1eb:docs/measurements/$preamble/raw.tar.xz" | tar -xJf - -C "$preamble" raw
git -C "$root" show "4f15f4a116d8dc2ce7078cb226e19a00942901a7:docs/measurements/$pp/raw.tar.xz" | tar -xJf - -C "$pp" --strip-components=1 results/raw
printf '%s\n' "${extra[@]}" >> dirs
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
    for f in "$dir"/{machine,report.*,table.md,table.txt}; do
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
while read -r hash dir _; do
    if [[ $dir == *2026-12-29* && -f $dir/run.log ]]; then
        awk -v id="${hash:0:16}" '/^sweep: held / {n++;h+=$3;s+=$5;k+=$8}
            /^sweep: finished$/ {done++}
            END {if(n && done==1) print id,k,n,h,s; else exit 1}' "$dir/run.log"
    fi
done < sources.tsv > recent-clocks
awk -F '\t' 'NR>1 && $1=="64037b9b36656297"{print $3,$4,$5,$6,$7,$8}' "$clock/costs.tsv" > clocks
for k in 1 2 3; do
    awk -v k="$k" '$1=="alone" && $3=="cpu2" && $4=="rc=0" {print k,$2}' "$plant/planted-k$k.log"
done > plants
