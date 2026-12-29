#!/bin/bash
# Fold the recorded weights and counters into the published tables.
set -euo pipefail
export LC_ALL=C
: "${WORK:?point to the directory used for count/run.sh}"
here=$(cd "$(dirname "$0")" && pwd)
out=$(realpath -m "$1")
mkdir -p "$out"
cd "$WORK/offline"
units=(raddbg_main radbin_main lnk sqlite3 shell lua33 ctest220 musl1336)
audited=(parentprobe offprobe auditfinal auditcert)
for a in parent fs-parent qcheck fs-qcheck "${audited[@]}"; do
    cmp parent.objects "$a.objects"
done
test "$(wc -l <parent.objects)" = 1591
cp parent.objects "$out/control-objects.sha256"
{
    for u in "${units[@]:0:3}"; do
        for a in fs-parent qcheck fs-qcheck "${audited[@]}"; do
            cmp "parent-$u.o" "$a-$u.o"
        done
        sha256sum "parent-$u.o"
    done
    sha256sum parent.objects
} >"$out/objects.sha256"
{
    printf 'arm\tparent\tstage'
    printf '\t%s' "${units[@]}"
    printf '\n'
    while read -r name from patch sha; do
        test -f "fs-$name-raddbg_main.hist" || continue
        for pre in fs- ''; do
            stage=driver
            if [[ -n $pre ]]; then stage=FILE_SCOPE; fi
            printf '%s\t%s\t%s' "$name" "$from" "$stage"
            awk -v prefix="${pre}$name-" -v units="${units[*]}" '
                BEGIN {
                    n=split(units,list," ")
                    for (i=1;i<=n;i++) {
                        file=prefix list[i] ".hist"
                        if ((getline line <file)>0) {
                            split(line,v," ")
                            if (v[1]!="TOTAL") exit 1
                            printf "\t%s",v[2]
                        } else printf "\t-"
                        close(file)
                    }
                    printf "\n"
                }
            '
        done
    done < "$here/../experiments/arms.tsv"
} > "$out/experiments.tsv"
{
    printf 'arm\tcounter'
    printf '\t%s' "${units[@]}"
    printf '\n'
    for a in "${audited[@]}"; do
        files=()
        for u in "${units[@]}"; do files+=("$a-$u.work"); done
        awk -v a="$a" '
            FNR==1 {j++}
            { if (NF!=2 || $2 !~ /^[0-9]+$/) exit 1
              v[$1,j]=$2; key[$1]=1 }
            END {
                for (k in key) {
                    printf "%s\t%s",a,k
                    for(i=1;i<=j;i++) {
                        if (!((k,i) in v)) exit 1
                        printf "\t%s", v[k,i]
                    }
                    printf "\n"
                }
            }
        ' "${files[@]}" |sort
    done
} > "$out/work.tsv"
