#!/bin/bash
# Fold each directory independently. The batch manifest embeds its absolute path.
set -euo pipefail
export LC_ALL=C
here=$(cd "$(dirname "$0")" && pwd)
out=$(realpath -m "$1")
mkdir -p "$out"
units=(raddbg_main radbin_main lnk sqlite3 shell lua33 ctest220 musl1336)
{ printf 'path\tname\tstage'; printf '\t%s' "${units[@]}"; printf '\n'; } >"$out/estimates.tsv"
{ printf 'path\tname\tcounter'; printf '\t%s' "${units[@]}"; printf '\n'; } >"$out/work.tsv"
for dir in "${@:2}"; do
    label=$(basename "$dir")
    (
        cd "$dir/offline"
        test "$(wc -l <parent.objects)" = 1591
        while read -r name _; do
            if test -s "fs-$name-raddbg_main.hist"; then
                for pre in fs- ''; do
                    stage=driver
                    if [[ -n $pre ]]; then stage=FILE_SCOPE; fi
                    cmp parent.objects "$pre$name.objects"
                    files=()
                    for u in "${units[@]}"; do files+=("$pre$name-$u.hist"); done
                    awk -v p="$label" -v n="$name" -v s="$stage" '
                        BEGIN {printf "%s\t%s\t%s",p,n,s}
                        FNR==1 {if ($1!="TOTAL") exit 1; printf "\t%s",$2; k++}
                        END {if(k!=8) exit 1; printf "\n"}' "${files[@]}" >>"$out/estimates.tsv"
                done
            elif test -s "$name-raddbg_main.work"; then
                cmp parent.objects "$name.objects"
                files=()
                for u in "${units[@]}"; do files+=("$name-$u.work"); done
                awk -v p="$label" -v a="$name" '
                    FNR==1 {j++}
                    { if (NF!=2 || $2 !~ /^[0-9]+$/) exit 1
                      v[$1,j]=$2; key[$1]=1 }
                    END {
                        if(j!=8) exit 1
                        for (k in key) {
                            printf "%s\t%s\t%s",p,a,k
                            for(i=1;i<=j;i++) printf "\t%s", ((k SUBSEP i) in v) ? v[k,i] : "-"
                            printf "\n"
                        }
                    }' "${files[@]}" |sort >>"$out/work.tsv"
            fi
        done <"$here/sources.tsv"
    )
done
