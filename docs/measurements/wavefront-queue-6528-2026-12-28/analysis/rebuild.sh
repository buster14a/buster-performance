#!/usr/bin/env bash
# Full offline check from local Git objects. Never invoke --sweep send or report.
set -euo pipefail
export LC_ALL=C GIT_NO_LAZY_FETCH=1 GIT_ALLOW_PROTOCOL=
unset BUSTER_CAMPAIGN_DIRECTORY BUSTER_SWEEP_DRIVER BUSTER_SWEEP_CORPORA BUSTER_SWEEP_LOCK BUSTER_SWEEP_PAUSE
[[ $# == 3 ]] || { echo "usage: bash $0 BUSTER PERFORMANCE NEW_DIRECTORY" >&2; exit 2; }
b=$(realpath "$1")
p=$(realpath "$2")
r=$(cd "$(dirname "$0")/.." && pwd -P)
bpin=1c4e6c05de1031a2c9f0b822fff075fa416a6d90
pin=41acd1e6701336642fb6cdc014b2a648ed1e2474
old=docs/measurements/benchpress-clocks-6528-2026-12-27
mkdir "$3"
cd "$3"
work=$PWD
mkdir current late
git -C "$b" archive "$bpin" src/buster | tar -xf - -C current
mkdir -p "$old"
git -C "$p" archive "$pin:$old" | tar -xf - -C "$old"
cc=${CC:-clang}
flags=(-std=c17 -Wall -Wextra -Werror -O2)
if [[ ${SANITIZE:-0} == 1 ]]; then
    flags+=(-O1 -g -fno-sanitize-recover=all -fno-omit-frame-pointer -fsanitize=address,undefined)
    # The production one-shot reader retains text until exit, as in the original replay.
    export ASAN_OPTIONS=detect_leaks=0:halt_on_error=1
fi
"$cc" "${flags[@]}" -Icurrent/src/buster/tools/dev "$old/analysis/reader.c" -lm -o read-current
"$cc" "${flags[@]}" "$r/analysis/extract.c" -o extract
bash "$old/analysis/reproduce.sh" "$b" "$p" "$work/prior"

# Each run is a separate scope. No cross-file or cross-boot timestamp join.
while IFS=$'\t' read -r id manifest data; do
    dst=late/$id
    mkdir "$dst"
    git -C "$p" show "$pin:$manifest/manifest" >"$dst/manifest"
    git -C "$p" show "$pin:$data/clocks.tsv" >"$dst/clocks.tsv"
    status=0
    prior/turns <"$dst/clocks.tsv" >"$dst/turns.tsv" 2>"$dst/runs.tsv" || status=$?
    if [[ $id == ccd5fdee0fe0dda6 ]]; then
        test "$status" = 3
        test -z "$(git -C "$p" ls-tree "$pin:$data" raw)"
    else
        test "$status" = 0
        git -C "$p" archive "$pin:$data" machine raw | tar -xf - -C "$dst"
    fi
    (cd prior && bash compare.sh "../$dst")
done <"$r/inputs/later.tsv" >later-readers.tsv

printf '%s\n' $'manifest\tgroup\tdriver\tcorpora\tstatus\taccepted\tshort\tretests\ttemplate_turns\theld_s\tmax_s\tgt120\tboundary_diff\tadmit_s\trequest_to_entry_s\tqueued_to_marker_s' >audit.tsv
printf '%s\n' $'manifest\tmanifest_sha256\taccepted_index_sha256\treport_sha256' >reports.tsv
for d in prior/{historic,matched,after,controls,observed,earlier}/???????????????? late/????????????????; do
    id=${d##*/}
    group=$(basename "$(dirname "$d")")
    manifest=$(sha256sum "$d/manifest" | cut -d' ' -f1)
    [[ $manifest == "$id"* ]]
    status=0
    ./read-current "$d" "$d/current.tsv" >"$d/current.out" || status=$?
    test "$status" = "$(cat "$d/base.status")"
    cmp "$d/current.tsv" "$d/base.tsv"
    cmp "$d/current.out" "$d/base.out"
    printf '%s\t%s\t%s\t%s\n' "$id" "$manifest" "$(sha256sum "$d/base.tsv" | cut -d' ' -f1)" "$(sha256sum "$d/base.out" | cut -d' ' -f1)" >>reports.tsv
    (cd "$d" && "$work/extract" "$id" "$group") >>profiles.tsv 2>>audit.tsv || { tail -1 audit.tsv >&2; exit 2; }
done
# The three two-driver fixtures must each describe the exact same base
# and head on both full manifests. Check this in the accepted indexes.
checked=0
while read -r cc_id opt_id; do
    pair=()
    for spec in "cc:$cc_id" "opt:$opt_id"; do
        files=(prior/*/"${spec#*:}"/current.tsv)
        test "${#files[@]}" = 1
        pair+=("$(awk -v driver="buster-${spec%:*}" -v id="${spec#*:}" '
            END {
                if ($1!="manifest" || $2!=id || $5!=driver || $6!=8 || $7>1) exit 2
                print $3, $4
            }' "${files[0]}")")
    done
    test -n "${pair[0]}"
    test "${pair[0]}" = "${pair[1]}"
    checked=$((checked+1))
done < <(awk -F '"' '/^ *\{ "[[:xdigit:]]+", "[[:xdigit:]]+" \},$/ {print $2,$4}' "$r/analysis/workloads.h")
test "$checked" = 3
bash "$r/analysis/receipts.sh"
for file in audit reports profiles; do
    cmp "$file.tsv" "$r/inputs/$file.tsv"
done
echo 'Three readers agree. All pinned reports, cell costs and turn boundaries match.'
