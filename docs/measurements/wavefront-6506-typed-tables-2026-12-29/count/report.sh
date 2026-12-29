#!/bin/bash
# Fold the recorded weights and counters into the published tables.
set -euo pipefail
export LC_ALL=C
: "${WORK:?point to the directory used for count/run.sh}"
out=$(realpath -m "$1")
mkdir -p "$out"
cd "$WORK/offline"
units=(raddbg_main radbin_main lnk sqlite3 shell lua33 ctest220 musl1336)
for a in parent fs-parent qcheck fs-qcheck; do
    cmp parent.objects "$a.objects"
done
test "$(wc -l <parent.objects)" = 1591
cp parent.objects "$out/control-objects.sha256"
{
    for u in "${units[@]:0:3}"; do
        for a in fs-parent qcheck fs-qcheck; do
            cmp "parent-$u.o" "$a-$u.o"
        done
        sha256sum "parent-$u.o"
    done
    sha256sum parent.objects
} >"$out/objects.sha256"
{
    printf 'unit\tstage\tparent\tqcheck\tdelta\tpercent\tbranches_before\tbranches_after\tcalls_before\tcalls_after\tgathers_before\tgathers_after\tvectors_before\tvectors_after\n'
    for u in "${units[@]}"; do
        for pre in fs- ''; do
            awk -v u="$u" -v pre="$pre" '
                $1=="TOTAL" {total[NR!=FNR]=$2;next}
                { for (i=2;i<=6;i++) sum[NR!=FNR,i]+=$i }
                END {
                    if (sum[0,2]!=total[0] || sum[1,2]!=total[1]) exit 1
                    printf "%s\t%s\t%d\t%d\t%d\t%.4f",u,pre ? "FILE_SCOPE":"driver",total[0],total[1],
                        total[1]-total[0],100*(total[1]/total[0]-1)
                    for (i=3;i<=6;i++) printf "\t%d\t%d",sum[0,i],sum[1,i]
                    printf "\n"
                }
            ' "${pre}parent-$u.hist" "${pre}qcheck-$u.hist"
        done
    done
} >"$out/cost.tsv"
for pre in fs- ''; do
    {
        printf 'unit\tstage\tarm\tfunction\tinstructions\tbranches\tcalls\tgathers\tvector_mnemonics\n'
        for u in "${units[@]}"; do
            for a in parent qcheck; do
                awk -v u="$u" -v pre="$pre" -v a="$a" 'BEGIN{OFS="\t"}
                    $1!="TOTAL" { print u, pre ? "FILE_SCOPE":"driver", a,$1,$2,$3,$4,$5,$6 }
                ' "${pre}$a-$u.hist"
            done
        done
    } >"$out/${pre}functions.tsv"
done
